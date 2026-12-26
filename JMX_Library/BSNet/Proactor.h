#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/thread/ServiceObject.h"
#include "BSNet/BaseSocket.h"

class CTask;
class CThreadManager;
struct IBSNet;

// Proactor: one I/O completion port, the completion key is the CEventHandler.
class CProactorIOCP : public CServiceObjectSock
{
    BS_DECLARE_DYNCREATE(CProactorIOCP)                 // 0

public:
    CProactorIOCP();
    virtual ~CProactorIOCP();                           // 1

    virtual DWORD Run(volatile LONG* pbStop, INT_PTR nIndex);   // 3
    // Posts one empty packet per running worker; a packet with key 0 ends a worker loop.
    virtual int SignalStop();                           // 4
    virtual BOOL AssociateHandle(HANDLE hHandle, CEventHandler* pHandler);     // 6
    virtual int CloseHandler(CEventHandler* pHandler, DWORD dwReason);         // 7
    // SignalStop, then closes the completion port.
    virtual void Close();                               // 9

protected:
    BOOL PostStopPacket();
    BOOL PostStopPackets(int nCount);

public:
    HANDLE  m_hPort;            // +4C
    DWORD   m_dwConcurrency;    // +50  twice the processor count
};

// Sets up a task registered by CNetEngine::RegisterProactor: message queue, job created from pClass
// and initialised with (pTask, pParam). Returns the job's Initialize result.
BOOL Proactor_Create(CRuntimeClass* pClass, CTask* pTask, CThreadManager* pThreadManager,
                     void* pParam);

// CProactorIOCP's close path: through the engine's listener when there is one, otherwise
// straight to the engine (session of the handler, dwReason).
int Proactor_NotifyHandlerClosed(IBSNet* pEngine, CEventHandler* pHandler, DWORD dwReason);
