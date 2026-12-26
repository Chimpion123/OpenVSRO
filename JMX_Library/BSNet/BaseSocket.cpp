#include "BaseSocket.h"

CBaseSocket::CBaseSocket()
{
    m_nKind = SOCK_KIND_NONE;
    m_bGraceful = FALSE;
    m_nRole = SOCK_ROLE_NONE;
    m_nPendingIo = 0;
    m_bRelease = FALSE;
}

CBaseSocket::~CBaseSocket()
{
}

// nullsub_991
int CBaseSocket::GetKind()
{
    return m_nKind;
}

void CBaseSocket::BeginIo()
{
    CSingleLockBS lock(&m_cs, TRUE);
    ++m_nPendingIo;
}

void CBaseSocket::EndIo()
{
    {
        CSingleLockBS lock(&m_cs, TRUE);
        if (--m_nPendingIo || !m_bRelease)
            return;
        m_bRelease = FALSE;
    }
    FreeToPool();
}

void CBaseSocket::ReleaseWhenIdle()
{
    {
        CSingleLockBS lock(&m_cs, TRUE);
        if (m_nPendingIo)
        {
            m_bRelease = TRUE;
            return;
        }
    }
    FreeToPool();
}
