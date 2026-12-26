#pragma once

#include <windows.h>
#include <list>
#include <new>
#include <string>
#include <type_traits>

#include "BSLib/BSAlloc.h"
#include "BSLib/BSDebug.h"
#include "BSLib/Que.h"
#include "BSLib/thread/SynchObject.h"

void NetEngineLog(DWORD dwFlags, const char* pszFormat, ...);

// Flags of the AllocItemBlock failure log.
// AgentServer 0x468170 (and the other instances)
#define CHUNK_ALLOCATOR_LOG_FLAGS 0x2000000

// The type of the objects of a chunk pool, as data. pfnConstruct makes one object in raw memory,
// pfnDestroy ends one; NULL when the type needs nothing done.
struct CHUNK_ITEM_TYPE
{
    size_t  nSize;
    void    (*pfnConstruct)(void* pItem);
    void    (*pfnDestroy)(void* pItem);
};

// A chunk pool of objects that it knows only as a CHUNK_ITEM_TYPE: the free list, the blocks and
// the counters. Not in the original, where every pool has its own copy of this code: the compiler
// would have to generate it for each of the several hundred pooled classes.
class CChunkPool
{
public:
    CChunkPool(const CHUNK_ITEM_TYPE& type, DWORD dwInitParam, int nItemsPerBlock,
               const char* pszName);
    ~CChunkPool();

    // 0x46e980: NULL or empty -> "Unknown".
    void SetName(const char* pszName);

    void GetStats(DWORD& dwTotal, DWORD& dwUsed, DWORD& dwFree);

    // The next free object, from a new block when the free list is empty. NULL when there is none.
    void* TakeItem();
    // NULL asserts.
    void ReturnItem(void* pItem);

    // Adds one block when the free list is empty.
    BOOL AllocItemBlock();
    // Destroys every object, also those in use.
    void FreeAllBlocks();

private:
    // What a block starts with; the objects follow. m_nItemsPerBlock may change between two blocks.
    struct alignas(__STDCPP_DEFAULT_NEW_ALIGNMENT__) BLOCK_HEADER
    {
        int nItems;
    };

    CChunkPool(const CChunkPool&);
    CChunkPool& operator=(const CChunkPool&);

    void* NewBlock(int nItems) const;
    void DestroyItems(BYTE* pItems, int nItems) const;

    typedef std::list<void*, BSAlloc<void*>::Type> BlockList;

public:
    DWORD_PTR     m_dw4;
    int           m_nItemsPerBlock;
    CQue<void*>   m_FreeQue;
    BlockList     m_Blocks;
    DWORD         m_dwInitParam;
    DWORD         m_nInUse;
    DWORD         m_nCapacity;
    std::string   m_strName;

private:
    const CHUNK_ITEM_TYPE m_Type;
};

// Pool that allocates T in arrays of m_nItemsPerBlock and hands them out from a free list.
// m_pfnInit (may be NULL) runs on every object taken from the free list.
template <class T>
class CChunkAllocatorST : public CChunkPool
{
public:
    typedef void (T::*PFN_INIT)(DWORD);

    // AgentServer 0x46f8d0: the pool has a name (m_strName), "Unknown" when none is given.
    CChunkAllocatorST(PFN_INIT pfnInit = NULL, DWORD dwInitParam = 0, int nItemsPerBlock = 500,
                      const char* pszName = NULL)
        : CChunkPool(ItemType(), dwInitParam, nItemsPerBlock, pszName)
    {
        m_pfnInit = pfnInit;
    }

    T* Alloc()
    {
        static_assert(!std::is_abstract_v<T>);
        T* p = static_cast<T*>(TakeItem());
        if (p && m_pfnInit)
            (p->*m_pfnInit)(m_dwInitParam);
        return p;
    }

    void Free(T* p)
    {
        ReturnItem(p);
    }

private:
    // As in new T[n]: the members that no constructor sets are left as they are.
    static void ConstructItem(void* pItem)
    {
        ::new (pItem) T;
    }

    static void DestroyItem(void* pItem)
    {
        static_cast<T*>(pItem)->~T();
    }

    static CHUNK_ITEM_TYPE ItemType()
    {
        static_assert(alignof(T) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__);
        CHUNK_ITEM_TYPE type = { sizeof(T), NULL, NULL };
        // An abstract class has a pool too (AQ_StorageUpdaterForCashPacakageItem), which stays empty.
        if constexpr (!std::is_trivially_default_constructible_v<T> && !std::is_abstract_v<T>)
            type.pfnConstruct = &ConstructItem;
        if constexpr (!std::is_trivially_destructible_v<T>)
            type.pfnDestroy = &DestroyItem;
        return type;
    }

public:
    PFN_INIT      m_pfnInit;
};

// Same pool behind a critical section.
template <class T>
class CChunkAllocatorMT : public CChunkAllocatorST<T>
{
public:
    typedef typename CChunkAllocatorST<T>::PFN_INIT PFN_INIT;

    // AgentServer 0x46dd20
    CChunkAllocatorMT(PFN_INIT pfnInit = NULL, DWORD dwInitParam = 0, int nItemsPerBlock = 500,
                      const char* pszName = NULL)
        : CChunkAllocatorST<T>(pfnInit, dwInitParam, nItemsPerBlock, pszName)
    {
    }

    ~CChunkAllocatorMT()
    {
        CSingleLockBS lock(&m_cs, TRUE);
        this->FreeAllBlocks();
    }

    T* Alloc()
    {
        CSingleLockBS lock(&m_cs, TRUE);
        return CChunkAllocatorST<T>::Alloc();
    }

    void Free(T* p)
    {
        CSingleLockBS lock(&m_cs, TRUE);
        CChunkAllocatorST<T>::Free(p);
    }

    void GetStats(DWORD& dwTotal, DWORD& dwUsed, DWORD& dwFree)
    {
        CSingleLockBS lock(&m_cs, TRUE);
        CChunkAllocatorST<T>::GetStats(dwTotal, dwUsed, dwFree);
    }

public:
    CCriticalSectionBS m_cs;            // +0x5C
};
