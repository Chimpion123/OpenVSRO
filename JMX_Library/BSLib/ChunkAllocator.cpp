#include "BSLib/ChunkAllocator.h"

#include <string.h>

CChunkPool::CChunkPool(const CHUNK_ITEM_TYPE& type, DWORD dwInitParam, int nItemsPerBlock,
                       const char* pszName)
    : m_Type(type)
{
    m_nItemsPerBlock = nItemsPerBlock;
    m_nInUse = 0;
    m_dwInitParam = dwInitParam;
    m_dw4 = 0;
    m_nCapacity = 0;
    SetName(pszName);
}

CChunkPool::~CChunkPool()
{
    FreeAllBlocks();
}

void CChunkPool::SetName(const char* pszName)
{
    if (pszName && lstrlenA(pszName) > 0)
        m_strName.assign(pszName, strlen(pszName));
    else
        m_strName.assign("Unknown", 7);
}

void CChunkPool::GetStats(DWORD& dwTotal, DWORD& dwUsed, DWORD& dwFree)
{
    dwTotal = m_nCapacity;
    dwUsed = m_nInUse;
    if (m_nInUse > m_nCapacity)
        BSAssertFail();
    dwFree = dwTotal >= dwUsed ? dwTotal - dwUsed : 0;
}

void* CChunkPool::TakeItem()
{
    void* pItem;
    if (!m_FreeQue.Pop(pItem))
    {
        AllocItemBlock();
        m_FreeQue.Pop(pItem);
    }
    if (!pItem)
        return NULL;
    ++m_nInUse;
    return pItem;
}

void CChunkPool::ReturnItem(void* pItem)
{
    if (!pItem)
    {
        BSAssertFail();
        return;
    }
    m_FreeQue.Push(pItem);
    --m_nInUse;
}

BOOL CChunkPool::AllocItemBlock()
{
    if (m_nItemsPerBlock <= 0 || m_FreeQue.GetSize())
        return FALSE;

    const int nItems = m_nItemsPerBlock;
    void* pBlock = NewBlock(nItems);
    if (!pBlock)
    {
        NetEngineLog(CHUNK_ALLOCATOR_LOG_FLAGS, "CChunkAllocatorST::AllocItemBlock() Failed");
        return FALSE;
    }
    m_Blocks.push_back(pBlock);
    BYTE* pItems = (BYTE*)pBlock + sizeof(BLOCK_HEADER);
    for (int i = 0; i < nItems; ++i)
        m_FreeQue.Push(pItems + i * m_Type.nSize);
    m_nCapacity = m_nItemsPerBlock * (DWORD)m_Blocks.size();
    return TRUE;
}

void CChunkPool::FreeAllBlocks()
{
    for (BlockList::iterator it = m_Blocks.begin(); it != m_Blocks.end(); ++it)
    {
        BLOCK_HEADER* pHeader = static_cast<BLOCK_HEADER*>(*it);
        DestroyItems((BYTE*)(pHeader + 1), pHeader->nItems);
        ::operator delete(pHeader);
    }
    m_Blocks.clear();
    m_FreeQue.m_Que.clear();
    m_nInUse = 0;
    m_nCapacity = 0;
}

// new T[nItems]: when a constructor throws, the objects made so far are destroyed again.
void* CChunkPool::NewBlock(int nItems) const
{
    BLOCK_HEADER* pHeader = static_cast<BLOCK_HEADER*>(
        ::operator new(sizeof(BLOCK_HEADER) + nItems * m_Type.nSize));
    pHeader->nItems = nItems;
    if (m_Type.pfnConstruct)
    {
        BYTE* pItems = (BYTE*)(pHeader + 1);
        int i = 0;
        try
        {
            for (; i < nItems; ++i)
                m_Type.pfnConstruct(pItems + i * m_Type.nSize);
        }
        catch (...)
        {
            DestroyItems(pItems, i);
            ::operator delete(pHeader);
            throw;
        }
    }
    return pHeader;
}

// delete[]: the last object first.
void CChunkPool::DestroyItems(BYTE* pItems, int nItems) const
{
    if (!m_Type.pfnDestroy)
        return;
    for (int i = nItems - 1; i >= 0; --i)
        m_Type.pfnDestroy(pItems + i * m_Type.nSize);
}
