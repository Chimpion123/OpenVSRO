#pragma once

#include <winsock2.h>
#include <windows.h>

#include "BSNet/BaseSocket.h"
#include "BSNet/QueMT.h"
#include "BSNet/security/BlowFish.h"

class CMsg;
class CTask;
struct IBSNet;
struct NETENGINE_DATAGRAM;

class __single_inheritance CSockDatagram;

// UDP socket of the engine. Received datagrams are framed like stream packets (no security);
// sends go through WSASendTo.
class CSockDatagram : public CBaseSocket
{
public:
    typedef int (CSockDatagram::*PFN_IO)(LPOVERLAPPED pOverlapped, DWORD dwBytes);

    CSockDatagram();
    virtual ~CSockDatagram();                                                   // 0

    // AssociateHandle, first WSARecvFrom.
    virtual BOOL AttachToProactor(CServiceObjectSock* pProactor, HANDLE hHandle); // 1
    virtual int OnIOCompletion(DWORD dwBytes, LPOVERLAPPED pOverlapped);         // 2
    // Closes the socket and resets the object. 0x8009 for NULL.
    virtual int Close();                                                        // 4
    // Overloads in reverse slot order: GetOverlapped() is slot 6, GetOverlapped(int) slot 5.
    virtual SOCK_OVERLAPPED* GetOverlapped();                                    // 6
    // The receive block for type 1, NULL otherwise.
    virtual SOCK_OVERLAPPED* GetOverlapped(int nType);                           // 5

    void ResetState();

    // Sock_Release_Pool528 (SockPool.cpp): Close, then back to the engine's datagram pool. The
    // original takes the socket as a parameter and does nothing for NULL; the caller tests it.
    void ReleaseToPool(IBSNet* pEngine);

    // CSockDatagram_OpenAndBind: UDP socket bound to INADDR_ANY:wPort (SO_REUSEADDR for a
    // non-zero port) and callbacks.
    BOOL Open(WORD wPort);
    void SetTask(CTask* pTask);

    // Session_InvokeCallback248: sends the message. The socket owns
    // the message afterwards (released when the send completed or failed).
    int Send(const sockaddr* pTo, CMsg* pMsg);

    int PostWSASendTo(const sockaddr* pTo, CMsg* pMsg);

    // completion callbacks (+0xCC)
    int OnRecvComplete(LPOVERLAPPED pOverlapped, DWORD dwBytes);
    int ReleaseSentMsg(LPOVERLAPPED pOverlapped, DWORD dwBytes);

protected:
    void InitCallbacks();
    int ParseRecvHeader(WORD* pwSize);
    int DispatchRecvMsg(CMsg* pMsg);
    int PostRecvFrom();

public:
    CSockIoBlock        m_ovRecv;           // +50  SOCK_IO_RECV
    CMsg*               m_pRecvMsg;         // +94
    CTask*              m_pTask;            // +98  receives the datagrams
    int                 m_nRecvMsgOffset;   // +A0
    volatile LONG       m_nPendingSends;    // +A4
    BYTE                m_bOpened;          // +A8
    CBlowFish           m_BlowFish;         // +AC  not used
    sockaddr_in         m_FromAddr;         // +B8  bind address, then the last sender
    int                 m_nFromLen;         // +C8
    PFN_IO              m_apfnIo[10];       // +CC  indexed by 2 * type + dw18
    void*               m_pfnF4;            // +F4  not used
};

// NETENGINE_DATAGRAM::CreateDatagramSocket / SendDatagram (NetEngine.h) are defined here
// (SockDatagram.cpp).
