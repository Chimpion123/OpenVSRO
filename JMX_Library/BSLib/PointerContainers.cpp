#include "BSLib/PointerList.h"
#include "BSLib/PointerMap.h"
#include "BSLib/StdextHash.h"

// The one copy of the containers of pointers (PointerMap.h).

template class CPointerTable<std::map<unsigned char, void*> >;
template class CPointerTable<std::map<unsigned short, void*> >;
template class CPointerTable<std::map<unsigned long, void*> >;
template class CPointerTable<std::map<int, void*> >;
template class CPointerTable<std::map<unsigned __int64, void*> >;
template class CPointerTable<std::map<std::string, void*> >;

template class CPointerTable<std::multimap<unsigned long, void*> >;
template class CPointerTable<std::multimap<int, void*> >;
template class CPointerTable<std::multimap<unsigned __int64, void*> >;
template class CPointerTable<std::multimap<std::string, void*> >;

template class CPointerTable<CPointerHash<unsigned short> >;
template class CPointerTable<CPointerHash<unsigned long> >;
template class CPointerTable<CPointerHash<int> >;
template class CPointerTable<CPointerHash<std::string> >;

template class CPointerChain<std::allocator<void*> >;
