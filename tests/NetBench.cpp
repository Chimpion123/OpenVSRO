// NetBench.cpp: the network engine (BSNet) under load, in one process over the loopback address.
//
// An echo server task and a client task run on one engine, as in a server module that listens and
// connects. Every echoed message is checked: its order on the connection, its size and its content,
// plain and encrypted. The phases: connect and handshake, small messages, large messages, one
// message at a time (latency), then connections that open and close. At the end no session and no
// message may be left. The exit code is 0 when everything was right; the rates are for comparing
// two builds on the same machine.
//
//     NetBench.exe [connections] [seconds of a phase]

#include <winsock2.h>
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include "BSLib/thread/ServiceObject.h"
#include "BSLib/thread/System.h"
#include "BSLib/thread/Task.h"
#include "BSNet/Msg.h"
#include "BSNet/NetEngine.h"
#include "BSNet/SockStream.h"

namespace
{

enum
{
    TASK_SERVER = 0x01000001,
    TASK_CLIENT = 0x01000002,

    MSG_ECHO    = 0x7001,
    MSG_KICK    = 0x7002,       // in the process only
    PORT        = 15999,
};

struct ECHO_HEAD
{
    DWORD   dwClient;
    DWORD   dwSeq;
    __int64 nSent;
    WORD    wFill;
};

struct CLIENT
{
    DWORD   dwSession;
    DWORD   dwSendSeq;
    DWORD   dwRecvSeq;
};

IBSNet* g_pNet;
std::vector<CLIENT> g_aClient;          // the client task only, but for the connecting thread
std::vector<int> g_mapSession;          // session ID -> index in g_aClient
std::vector<__int64> g_vecLatency;
CRITICAL_SECTION g_csClient;
volatile LONG g_nHandshaked;
volatile LONG g_nClosed;
volatile LONG g_nServerClosed;
volatile LONG g_nErrors;
volatile LONG g_nEchoed;
volatile LONG g_nOutstanding;
volatile LONG g_bRunning;               // the client task answers an echo with the next message
volatile LONG g_bLatency;
volatile LONG g_bChurn;                 // the client task closes after the first echo
int g_nFill;

__int64 Now()
{
    LARGE_INTEGER li;
    QueryPerformanceCounter(&li);
    return li.QuadPart;
}

double Seconds(__int64 nTicks)
{
    LARGE_INTEGER li;
    QueryPerformanceFrequency(&li);
    return (double)nTicks / (double)li.QuadPart;
}

void Fail(const char* pszText, DWORD dw1, DWORD dw2)
{
    if (InterlockedIncrement(&g_nErrors) <= 20)
        printf("NetBench: ERROR %s (%lu, %lu)\n", pszText, dw1, dw2);
}

void SendEcho(int nClient)
{
    CLIENT& c = g_aClient[nClient];
    CMsg* pMsg = g_pNet->AllocMsg((c.dwSendSeq & 3) == 3);
    pMsg->SetOpcode(MSG_ECHO);
    ECHO_HEAD head;
    head.dwClient = nClient;
    head.dwSeq = c.dwSendSeq++;
    // Sizes around the average, so that packets start at every offset of the receive buffer.
    head.wFill = (WORD)(g_nFill ? g_nFill / 2 + (head.dwSeq * 37 + nClient) % g_nFill : 0);
    head.nSent = Now();
    pMsg->WriteBytes(&head, sizeof(head));
    BYTE aFill[4096];
    for (int i = 0; i < head.wFill; ++i)
        aFill[i] = (BYTE)(head.dwSeq + i);
    pMsg->WriteBytes(aFill, head.wFill);
    int nResult = g_pNet->SendMsg(c.dwSession, pMsg);
    if (nResult)
        Fail("send", nResult, nClient);
    g_pNet->ReleaseMsg(pMsg);
}

// One thread that takes the messages of its task's queue, as CServerProcessBase does.
class CBenchProcess : public CServiceObject
{
public:
    virtual DWORD Run(volatile LONG* pbStop, INT_PTR)
    {
        CTask* pTask = (CTask*)m_pOwner;
        while (!*pbStop)
        {
            CMsg* pMsg = NULL;
            if (!pTask->m_pQueue->Pop(&pMsg, INFINITE, FALSE))
                break;
            if (!pMsg)
                continue;
            OnMsg(pMsg);
            g_pNet->ReleaseMsg(pMsg);
        }
        return 0;
    }

    virtual int SignalStop()
    {
        return 1;
    }

    virtual void OnMsg(CMsg* pMsg) = 0;
};

class CBenchServer : public CBenchProcess
{
    BS_DECLARE_DYNCREATE(CBenchServer)

public:
    virtual void OnMsg(CMsg* pMsg)
    {
        DWORD dwSession = pMsg->GetSessionID();
        switch (pMsg->GetOpcode())
        {
        case SESSION_EVENT_CONNECTED:
        {
            SECURITY_HANDSHAKE_PARAM param;
            memset(&param, 0, sizeof(param));
            param.bOptions = SECURITY_OPT_BLOWFISH | SECURITY_OPT_COUNT_CRC;
            param.dwCountSeed = dwSession % 255 + 1;
            param.dwCrcSeed = dwSession % 251 + 1;
            for (int i = 0; i < 8; ++i)
                param.BlowFishKey[i] = (BYTE)(dwSession + 17 * i + 1);
            if (!g_pNet->StartHandshake(dwSession, &param))
                Fail("handshake start", dwSession, 0);
            break;
        }
        case SESSION_EVENT_CLOSED:
            InterlockedIncrement(&g_nServerClosed);
            break;
        case MSG_ECHO:
        {
            BYTE aData[8192];
            WORD wSize = pMsg->GetUnreadSize();
            pMsg->ReadBytes(aData, wSize);
            CMsg* pReply = g_pNet->AllocMsg((((ECHO_HEAD*)aData)->dwSeq & 7) == 5);
            pReply->SetOpcode(MSG_ECHO);
            pReply->WriteBytes(aData, wSize);
            g_pNet->SendMsg(dwSession, pReply);
            g_pNet->ReleaseMsg(pReply);
            break;
        }
        }
    }
};

class CBenchClient : public CBenchProcess
{
    BS_DECLARE_DYNCREATE(CBenchClient)

public:
    virtual void OnMsg(CMsg* pMsg)
    {
        DWORD dwSession = pMsg->GetSessionID();
        switch (pMsg->GetOpcode())
        {
        case SESSION_EVENT_HANDSHAKED:
            InterlockedIncrement(&g_nHandshaked);
            if (g_bChurn)
            {
                EnterCriticalSection(&g_csClient);      // until Connect has stored the session
                int nClient = g_mapSession[dwSession];
                LeaveCriticalSection(&g_csClient);
                SendEcho(nClient);
            }
            break;
        case SESSION_EVENT_CLOSED:
            if (!g_bChurn)
                Fail("connection lost", dwSession, 0);
            InterlockedIncrement(&g_nClosed);
            break;
        case MSG_KICK:
        {
            int nClient, nWindow;
            pMsg->Read(nClient).Read(nWindow);
            while (nWindow-- > 0)
                SendEcho(nClient);
            break;
        }
        case MSG_ECHO:
            OnEcho(pMsg);
            break;
        }
    }

    void OnEcho(CMsg* pMsg)
    {
        ECHO_HEAD head;
        pMsg->ReadBytes(&head, sizeof(head));
        CLIENT& c = g_aClient[head.dwClient];
        if (c.dwSession != pMsg->GetSessionID())
            Fail("wrong connection", c.dwSession, pMsg->GetSessionID());
        if (head.dwSeq != c.dwRecvSeq)
            Fail("order", head.dwSeq, c.dwRecvSeq);
        c.dwRecvSeq = head.dwSeq + 1;
        if (pMsg->GetUnreadSize() != head.wFill)
        {
            Fail("size", pMsg->GetUnreadSize(), head.wFill);
            return;
        }
        BYTE aFill[4096];
        pMsg->ReadBytes(aFill, head.wFill);
        for (int i = 0; i < head.wFill; ++i)
        {
            if (aFill[i] != (BYTE)(head.dwSeq + i))
            {
                Fail("content", head.dwSeq, i);
                break;
            }
        }
        InterlockedIncrement(&g_nEchoed);
        if (g_bLatency)
            g_vecLatency.push_back(Now() - head.nSent);
        if (g_bChurn)
            g_pNet->DisconnectSession(c.dwSession, 1);
        else if (g_bRunning)
            SendEcho(head.dwClient);
        else
            InterlockedDecrement(&g_nOutstanding);
    }
};

BS_IMPLEMENT_DYNCREATE(CBenchServer, &CServiceObject::classCServiceObject)
BS_IMPLEMENT_DYNCREATE(CBenchClient, &CServiceObject::classCServiceObject)

BOOL WaitFor(volatile LONG* pn, LONG nTarget, DWORD dwTimeout)
{
    for (DWORD dwStart = GetTickCount(); *pn != nTarget; Sleep(1))
    {
        if (GetTickCount() - dwStart > dwTimeout)
            return FALSE;
    }
    return TRUE;
}

BOOL Connect(int nClient)
{
    EnterCriticalSection(&g_csClient);
    CLIENT& c = g_aClient[nClient];
    memset(&c, 0, sizeof(c));
    c.dwSession = g_pNet->Connect("127.0.0.1", PORT, NULL, TASK_CLIENT, 0);
    if (c.dwSession >= g_mapSession.size())
        g_mapSession.resize(c.dwSession + 1000);
    if (c.dwSession)
        g_mapSession[c.dwSession] = nClient;
    LeaveCriticalSection(&g_csClient);
    if (!c.dwSession)
        Fail("connect", nClient, WSAGetLastError());
    return c.dwSession != 0;
}

double CpuSeconds()
{
    FILETIME ftCreate, ftExit, ftKernel, ftUser;
    GetProcessTimes(GetCurrentProcess(), &ftCreate, &ftExit, &ftKernel, &ftUser);
    ULONGLONG n = ((ULONGLONG)ftKernel.dwHighDateTime << 32) + ftKernel.dwLowDateTime
                + ((ULONGLONG)ftUser.dwHighDateTime << 32) + ftUser.dwLowDateTime;
    return (double)n / 1e7;
}

// Lets the client task send the first nWindow messages of a connection.
void Kick(int nClient, int nWindow)
{
    CMsg* pMsg = g_pNet->AllocMsg(FALSE);
    pMsg->SetOpcode(MSG_KICK);
    pMsg->Write(nClient);
    pMsg->Write(nWindow);
    if (!g_pNet->GetProactor(TASK_CLIENT)->m_pQueue->Push(pMsg))
        Fail("kick", nClient, 0);
}

void Phase(const char* pszName, int nClients, int nWindow, int nFill, int nSeconds)
{
    g_nFill = nFill;
    g_bLatency = nWindow == 1;
    g_vecLatency.clear();
    g_nEchoed = 0;
    g_nOutstanding = nClients * nWindow;
    g_bRunning = 1;
    double dCpu = CpuSeconds();
    __int64 nStart = Now();
    for (int i = 0; i < nClients; ++i)
        Kick(i, nWindow);
    Sleep(nSeconds * 1000);
    LONG nEchoed = g_nEchoed;
    double dTime = Seconds(Now() - nStart);
    dCpu = CpuSeconds() - dCpu;
    g_bRunning = 0;
    if (!WaitFor(&g_nOutstanding, 0, 20000))
        Fail("messages lost", g_nOutstanding, 0);
    printf("NetBench: %-8s %4d connections, window %3d, about %4d bytes: %8.0f echoes/s, "
           "%5.1f us CPU per echo", pszName, nClients, nWindow, nFill, nEchoed / dTime,
           nEchoed ? dCpu * 1e6 / nEchoed : 0);
    if (g_bLatency && !g_vecLatency.empty())
    {
        std::sort(g_vecLatency.begin(), g_vecLatency.end());
        size_t n = g_vecLatency.size();
        printf(", latency p50 %.0f us, p99 %.0f us, max %.0f us", Seconds(g_vecLatency[n / 2]) * 1e6,
               Seconds(g_vecLatency[n * 99 / 100]) * 1e6, Seconds(g_vecLatency[n - 1]) * 1e6);
    }
    printf("\n");
    fflush(stdout);
}

} // namespace

int main(int argc, char** argv)
{
    int nClients = argc > 1 ? atoi(argv[1]) : 200;
    int nSeconds = argc > 2 ? atoi(argv[2]) : 3;
    InitializeCriticalSection(&g_csClient);

    CNetEngine* pEngine = new CNetEngine;
    g_pNet = pEngine;
    BSNET_INIT_PARAM param;
    param.dwFlags = BSNET_FLAG_SERVER | BSNET_FLAG_LARGE;
    param.nAcceptCount = 100;
    param.nSendFileType = 1;
    param.nRecvFileType = 1;
    param.aSocket[0].dwSessionParam = TASK_SERVER;
    param.aSocket[1].dwSessionParam = TASK_CLIENT;
    param.dw8C = 0;
    param.dw90 = 0;
    if (!g_pNet->Initialize(param)
        || !g_pNet->StartProactorWorkers(NETENGINE_TASK_LISTEN, 1, 0, 0, 0, NULL)
        || !g_pNet->StartProactorWorkers(NETENGINE_TASK_IO, 0, 0, 0, 0, NULL)
        || !g_pNet->RegisterProactor(TASK_SERVER, NULL, &CBenchServer::classCBenchServer, NULL)
        || !g_pNet->RegisterProactor(TASK_CLIENT, NULL, &CBenchClient::classCBenchClient, NULL)
        || !g_pNet->StartProactorWorkers(TASK_SERVER, 1, 0, 0, 0, NULL)
        || !g_pNet->StartProactorWorkers(TASK_CLIENT, 1, 0, 0, 0, NULL)
        || !g_pNet->Listen("127.0.0.1", PORT))
    {
        printf("NetBench: the engine does not start\n");
        return 1;
    }

    // connect and handshake
    g_aClient.resize(nClients);
    __int64 nStart = Now();
    for (int i = 0; i < nClients; ++i)
        Connect(i);
    if (!WaitFor(&g_nHandshaked, nClients, 20000))
        Fail("handshakes", g_nHandshaked, nClients);
    printf("NetBench: %d connections with handshake: %.0f/s\n", nClients,
           nClients / Seconds(Now() - nStart));

    if (!g_nErrors)
    {
        Phase("small", nClients, 32, 40, nSeconds);
        Phase("large", nClients, 8, 2400, nSeconds);
        Phase("latency", 1, 1, 40, nSeconds);
        Phase("game", nClients, 1, 100, nSeconds);
    }

    // connections that open, echo once and close
    g_bChurn = 1;
    g_bRunning = 0;
    g_nFill = 40;
    for (int i = 0; i < nClients; ++i)
        g_pNet->DisconnectSession(g_aClient[i].dwSession, 1);
    LONG nTotal = nClients;
    nStart = Now();
    for (int nRound = 0; nRound < 10 && !g_nErrors; ++nRound)
    {
        if (!WaitFor(&g_nClosed, nTotal, 20000) || !WaitFor(&g_nServerClosed, nTotal, 20000))
        {
            Fail("closed connections", g_nClosed, g_nServerClosed);
            break;
        }
        if (!nRound)
            nStart = Now();
        for (int i = 0; i < nClients; ++i)
            Connect(i);
        nTotal += nClients;
    }
    if (!WaitFor(&g_nClosed, nTotal, 20000) || !WaitFor(&g_nServerClosed, nTotal, 20000))
        Fail("closed connections", g_nClosed, g_nServerClosed);
    printf("NetBench: open, echo, close: %.0f/s\n", (nTotal - nClients) / Seconds(Now() - nStart));

    // Nothing may be left: the last messages are released right after their events.
    NETENGINE_STATISTICS stats;
    for (int i = 0; i < 200; ++i)
    {
        g_pNet->GetStatistics(BSNET_STAT_MSG_POOL | BSNET_STAT_SESSIONS, &stats);
        if (!stats.dwMsgUsed && !stats.dwSessionUsed)
            break;
        Sleep(10);
    }
    if (stats.dwMsgUsed || stats.dwSessionUsed)
        Fail("messages, sessions left", stats.dwMsgUsed, stats.dwSessionUsed);

    printf("NetBench: %s\n", g_nErrors ? "FAILED" : "done");
    fflush(stdout);
    g_pNet->Shutdown();
    return g_nErrors ? 1 : 0;
}
