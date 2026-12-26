#include "BSLib/DB/CustomAllocator.h"

namespace
{

// The records of every class begin with their CDBRecord part (DBRecord_Construct, RecordT.h).
void DestroyRecord(void* pRecord)
{
    static_cast<CDBRecord*>(pRecord)->~CDBRecord();
}

CHUNK_ITEM_TYPE RecordType(const CDBTableInfo* pInfo)
{
    CHUNK_ITEM_TYPE type = { (size_t)pInfo->m_pRecordClass->m_nObjectSize, pInfo->m_pfnConstruct,
                             &DestroyRecord };
    return type;
}

}

CCustomAllocator::CCustomAllocator(CDBTable* pTable, const CDBTableInfo* pInfo, BOOL bMT)
    : _record_allocator(pTable),
      m_Pool(RecordType(pInfo), 0, ITEMS_PER_BLOCK, pInfo->m_strTable.c_str()),
      m_bMT(bMT)
{
}

CCustomAllocator::~CCustomAllocator()
{
    // Nobody else uses the pool any more; the original locks the MT one here all the same.
    CSingleLockBS lock(&m_cs, m_bMT);
    m_Pool.FreeAllBlocks();
}

CDBRecord* CCustomAllocator::AllocRecord()
{
    if (!m_bMT)
        return static_cast<CDBRecord*>(m_Pool.TakeItem());
    CSingleLockBS lock(&m_cs, TRUE);
    return static_cast<CDBRecord*>(m_Pool.TakeItem());
}

void CCustomAllocator::FreeRecord(CDBRecord* pRecord)
{
    if (!m_bMT)
    {
        m_Pool.ReturnItem(pRecord);
        return;
    }
    CSingleLockBS lock(&m_cs, TRUE);
    m_Pool.ReturnItem(pRecord);
}

void CCustomAllocator::vf03(DWORD* pdwTotal, DWORD* pdwUsed)
{
    CSingleLockBS lock(&m_cs, m_bMT);
    DWORD dwFree;
    m_Pool.GetStats(*pdwTotal, *pdwUsed, dwFree);
}
