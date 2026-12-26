#include "PeerProcess.h"

#include "BSNet/Msg.h"
#include "BSNet/NetEngine.h"

// ---------------------------------------------------------------------------------------------
// CPeerProcessIOCP

BS_IMPLEMENT_DYNCREATE(CPeerProcessIOCP, &CServiceObjectSock::classCServiceObjectSock)

CPeerProcessIOCP::CPeerProcessIOCP()
{
    m_nWorkers = 0;
    m_hPort = INVALID_HANDLE_VALUE;
    m_hPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 2);
}

CPeerProcessIOCP::~CPeerProcessIOCP()
{
    Close();
}

BOOL CPeerProcessIOCP::Initialize(void* pOwner, void* pParam)
{
    m_pOwner = pOwner;
    m_pParam = pParam;
    return TRUE;
}

void CPeerProcessIOCP::Close()
{
    SignalStop();
    if (m_hPort)
    {
        CloseHandle(m_hPort);
        m_hPort = NULL;
    }
}

DWORD CPeerProcessIOCP::Run(volatile LONG* pbStop, INT_PTR /*nIndex*/)
{
    InterlockedIncrement(&m_nWorkers);
    // SignalStop may have sampled zero workers before this thread started.
    while (!pbStop || !*pbStop)
    {
        DWORD dwBytes = 0;
        ULONG_PTR ulKey = 0;
        LPOVERLAPPED pOverlapped = NULL;
        BOOL bOk = GetQueuedCompletionStatus(m_hPort, &dwBytes, &ulKey, &pOverlapped, INFINITE);
        if (!ulKey || (!bOk && !pOverlapped))
            break;
        CEventHandler* pHandler = (CEventHandler*)ulKey;
        const bool pooled = pOverlapped && ((BS_OVERLAPPED*)pOverlapped)->dwNotPooled == 0;
        if (!bOk && pooled)
        {
            NetEngine_ReleaseMsg(pOverlapped);
            continue;
        }
        if (pHandler->OnIOCompletion(dwBytes, pOverlapped) && pooled)
            NetEngine_ReleaseMsg(pOverlapped);
    }
    InterlockedDecrement(&m_nWorkers);
    return 0;
}

BOOL CPeerProcessIOCP::PostStopPacket()
{
    if (m_hPort == NULL)
        return FALSE;
    return PostQueuedCompletionStatus(m_hPort, 0x44, 0, NULL) != 0;
}

BOOL CPeerProcessIOCP::PostStopPackets(int nCount)
{
    BOOL bPosted = TRUE;
    for (int i = 0; i < nCount; ++i)
    {
        if (!PostStopPacket())
            bPosted = FALSE;
    }
    return bPosted;
}

int CPeerProcessIOCP::SignalStop()
{
    CSingleLockBS lock(&m_cs, TRUE);
    int nWorkers = m_nWorkers;
    if (nWorkers)
        return PostStopPackets(nWorkers);
    // SR_GameServer 0x985BCB, SR_ShardManager 0x6D892B, GatewayServer 0x49C98F and
    // sro_client 0x4C6CA0: no workers to stop is also success.
    return 1;
}

BOOL CPeerProcessIOCP::AssociateHandle(HANDLE hHandle, CEventHandler* pHandler)
{
    return CreateIoCompletionPort(hHandle, m_hPort, (ULONG_PTR)pHandler, m_nWorkers)
           || GetLastError() == ERROR_INVALID_PARAMETER;
}

int CPeerProcessIOCP::CloseHandler(CEventHandler* /*pHandler*/, DWORD /*dwParam*/)
{
    return 1;
}
