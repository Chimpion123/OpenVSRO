#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSLib/thread/ServiceObject.h"
#include "BSNet/BaseSocket.h"

// Peer (datagram) process: completion port with a fixed concurrency of 2. The
// worker loops ignore the stop flag and end on a packet with key 0.
class CPeerProcessIOCP : public CServiceObjectSock
{
    BS_DECLARE_DYNCREATE(CPeerProcessIOCP)              // 0

public:
    CPeerProcessIOCP();
    virtual ~CPeerProcessIOCP();                        // 1

    virtual BOOL Initialize(void* pOwner, void* pParam);    // 2
    virtual DWORD Run(volatile LONG* pbStop, INT_PTR nIndex);   // 3
    // Posts one empty packet per running worker.
    virtual int SignalStop();                           // 4
    virtual BOOL AssociateHandle(HANDLE hHandle, CEventHandler* pHandler);     // 6
    virtual int CloseHandler(CEventHandler* pHandler, DWORD dwParam);          // 7
    virtual void Close();                               // 9

protected:
    BOOL PostStopPacket();
    BOOL PostStopPackets(int nCount);

public:
    HANDLE          m_hPort;        // +4C
    volatile LONG   m_nWorkers;     // +50  threads inside Run (m_nActive stays 0)
};
