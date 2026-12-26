#include "Proactor.h"

#include <string.h>

#include "BSLib/thread/Task.h"
#include "BSNet/NetEngine.h"
#include "BSNet/NetEngineLog.h"
#include "BSNet/QueMT.h"
#include "BSNet/SockListener.h"
#include "BSNet/SockStream.h"

// ---------------------------------------------------------------------------------------------
// Close path shared by the proactors

int Proactor_NotifyHandlerClosed(IBSNet* pEngine, CEventHandler* pHandler, DWORD dwReason)
{
    CSockListener* pListener = NetEngine_GetListener(pEngine);
    if (pListener)
        return pListener->ForwardHandlerClosed(static_cast<CBaseSocket*>(pHandler), dwReason);
    return NetEngine_CloseSession(static_cast<CSockStream*>(pHandler)->GetOwnerSessionID(),
                                  dwReason);
}

// ---------------------------------------------------------------------------------------------
// CProactorIOCP

BS_IMPLEMENT_DYNCREATE(CProactorIOCP, &CServiceObjectSock::classCServiceObjectSock)

CProactorIOCP::CProactorIOCP()
{
    m_hPort = NULL;
    m_nActive = 0;
    m_dwConcurrency = 0;
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    m_dwConcurrency = 2 * si.dwNumberOfProcessors;
    m_hPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, m_dwConcurrency);
}

CProactorIOCP::~CProactorIOCP()
{
    Close();
}

void CProactorIOCP::Close()
{
    SignalStop();
    if (m_hPort)
    {
        CloseHandle(m_hPort);
        m_hPort = NULL;
    }
}

BOOL CProactorIOCP::AssociateHandle(HANDLE hHandle, CEventHandler* pHandler)
{
    if (CreateIoCompletionPort(hHandle, m_hPort, (ULONG_PTR)pHandler, m_dwConcurrency)
        || GetLastError() == ERROR_INVALID_PARAMETER)
    {
        return TRUE;
    }
    NetEngineLog(0x2000000,
                 "\xC4\xC9\xBF\xA2! CreateIoCompletionPort(%d, %d, %d, %d) \xBD\xC7\xC6\xD0!!! "
                 "[LastError: %d]",
                 hHandle, m_hPort, pHandler, m_dwConcurrency, GetLastError());
    return FALSE;
}

DWORD CProactorIOCP::Run(volatile LONG* pbStop, INT_PTR /*nIndex*/)
{
    if (*pbStop)
        return 0;

    InterlockedIncrement(&m_nActive);
    DWORD dwBytes = 0;
    ULONG_PTR ulKey = 0;
    LPOVERLAPPED pOverlapped = NULL;
    while (!*pbStop)
    {
        ulKey = 0;
        pOverlapped = NULL;
        BOOL bOk = GetQueuedCompletionStatus(m_hPort, &dwBytes, &ulKey, &pOverlapped, INFINITE);
        if (!pOverlapped)
            break;
        CBaseSocket* pHandler = (CBaseSocket*)ulKey;
        if (pHandler == NULL)
            break;

        BS_OVERLAPPED* pIo = (BS_OVERLAPPED*)pOverlapped;
        const bool pooled = pIo->dwNotPooled == 0;
        if (pIo->dwIoType == 3)
        {
            CloseHandler(pHandler, 6);
            continue;
        }

        if (!bOk)
        {
            // A failed pooled CMsg is released once here and not dispatched.
            if (pooled)
                NetEngine_ReleaseMsg(pOverlapped);
            if (pHandler->m_nKind == SOCK_KIND_STREAM)
            {
                CloseHandler(pHandler, 3);
                continue;
            }
            if (pooled)
                continue;
        }

        int nResult = pHandler->OnIOCompletion(dwBytes, pOverlapped);
        if (nResult)
        {
            if (pooled)
                NetEngine_ReleaseMsg(pOverlapped);
            if (nResult & 0x8000)
                CloseHandler(pHandler, (DWORD)(WORD)nResult << 16);
        }
    }
    InterlockedDecrement(&m_nActive);
    return 0;
}

BOOL CProactorIOCP::PostStopPacket()
{
    if (m_hPort == NULL)
        return FALSE;
    return PostQueuedCompletionStatus(m_hPort, 0x44, 0, NULL) != 0;
}

BOOL CProactorIOCP::PostStopPackets(int nCount)
{
    BOOL bPosted = TRUE;
    for (int i = 0; i < nCount; ++i)
    {
        if (!PostStopPacket())
            bPosted = FALSE;
    }
    return bPosted;
}

int CProactorIOCP::SignalStop()
{
    CSingleLockBS lock(&m_cs, TRUE);
    int nActive = m_nActive;
    if (nActive)
        return PostStopPackets(nActive);
    // No workers to stop: all eight server builds and sro_client return success.
    return 1;
}

int CProactorIOCP::CloseHandler(CEventHandler* pHandler, DWORD dwReason)
{
    return Proactor_NotifyHandlerClosed(g_pNetEngine, pHandler, dwReason);
}

// ---------------------------------------------------------------------------------------------
// Proactor_Create

BOOL Proactor_Create(CRuntimeClass* pClass, CTask* pTask, CThreadManager* pThreadManager,
                     void* pParam)
{
    pTask->m_pThreadManager = pThreadManager;

    pTask->m_pQueue = new CQueMT<CMsg*>;
    pTask->m_desc.pOwner = pTask;

    CServiceObject* pJob = static_cast<CServiceObject*>(pClass->CreateObject());
    pTask->m_desc.pJob = pJob;
    if (!pJob)          // a class without factory, or a faulting one
        return FALSE;
    return pJob->Initialize(pTask, pParam);
}
