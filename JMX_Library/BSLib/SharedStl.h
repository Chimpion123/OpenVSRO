#pragma once

// The parts of the C++ library that nearly every source uses are compiled once, in SharedStl.cpp.
//
// The compiler generates the functions of a container again in every source that uses it, and the
// linker throws all copies but one away. "extern template" alone does not change that: this
// compiler still generates the inline functions of the class. It does not for functions that come
// from a DLL, so they are declared as such, which is how the library declares its own strings
// when it is a DLL. The linker resolves the import to the function in SharedStl.cpp (it reports
// this as LNK4217, which targets.py switches off).
//
// Only functions with a body of some size are listed. What a loop calls for every element (begin,
// end, size, operator[] of a vector or string, the iterators, c_str) stays inline. A function that
// is missing here is only compiled more often, and a source that does not include this file
// (PCH=0) compiles its own copies.
//
// It belongs into a precompiled header, behind the headers of the library.

#include <list>
#include <map>
#include <set>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#ifdef BS_SHARED_STL_DEFINE         // SharedStl.cpp
#define BS_SHARED template
#else
#define BS_SHARED extern template __declspec(dllimport)
#endif

#pragma warning(push)
#pragma warning(disable: 4251 4275)     // a member or base class that is not from a DLL

#define BS_SHARED_STRING(S, C)                                                                          \
    BS_SHARED S::basic_string() noexcept;                                                               \
    BS_SHARED S::basic_string(const S&);                                                                \
    BS_SHARED S::basic_string(S&&) noexcept;                                                            \
    BS_SHARED S::basic_string(const C*);                                                                \
    BS_SHARED S::basic_string(const C*, size_t);                                                        \
    BS_SHARED S::basic_string(size_t, C);                                                               \
    BS_SHARED S::~basic_string() noexcept;                                                              \
    BS_SHARED S& S::operator=(const S&);                                                                \
    BS_SHARED S& S::operator=(S&&) noexcept;                                                            \
    BS_SHARED S& S::operator=(const C*);                                                                \
    BS_SHARED S& S::operator=(C);                                                                       \
    BS_SHARED S& S::assign(const S&);                                                                   \
    BS_SHARED S& S::assign(const S&, size_t, size_t);                                                   \
    BS_SHARED S& S::assign(const C*);                                                                   \
    BS_SHARED S& S::assign(const C*, size_t);                                                           \
    BS_SHARED S& S::assign(size_t, C);                                                                  \
    BS_SHARED S& S::operator+=(const S&);                                                               \
    BS_SHARED S& S::operator+=(const C*);                                                               \
    BS_SHARED S& S::operator+=(C);                                                                      \
    BS_SHARED S& S::append(const S&);                                                                   \
    BS_SHARED S& S::append(const S&, size_t, size_t);                                                   \
    BS_SHARED S& S::append(const C*);                                                                   \
    BS_SHARED S& S::append(const C*, size_t);                                                           \
    BS_SHARED S& S::append(size_t, C);                                                                  \
    BS_SHARED void S::push_back(C);                                                                     \
    BS_SHARED void S::resize(size_t, C);                                                                \
    BS_SHARED void S::reserve(size_t);                                                                  \
    BS_SHARED void S::clear() noexcept;                                                                 \
    BS_SHARED void S::swap(S&) noexcept;                                                                \
    BS_SHARED S& S::erase(size_t);                                                                      \
    BS_SHARED S& S::erase(size_t, size_t);                                                              \
    BS_SHARED S& S::insert(size_t, const S&);                                                           \
    BS_SHARED S& S::insert(size_t, const C*);                                                           \
    BS_SHARED S& S::replace(size_t, size_t, const S&);                                                  \
    BS_SHARED S& S::replace(size_t, size_t, const C*);                                                  \
    BS_SHARED size_t S::find(const S&, size_t) const noexcept;                                          \
    BS_SHARED size_t S::find(const C*, size_t) const noexcept;                                          \
    BS_SHARED size_t S::find(C, size_t) const noexcept;                                                 \
    BS_SHARED size_t S::rfind(const C*, size_t) const noexcept;                                         \
    BS_SHARED size_t S::rfind(C, size_t) const noexcept;                                                \
    BS_SHARED S S::substr(size_t, size_t) const;                                                        \
    BS_SHARED int S::compare(const S&) const noexcept;                                                  \
    BS_SHARED int S::compare(const C*) const;                                                           \
    BS_SHARED bool S::_Equal(const S&) const noexcept;                                                  \
    BS_SHARED bool S::_Equal(const C*) const noexcept;                                                  \
    BS_SHARED S std::operator+(const S&, const S&);                                                     \
    BS_SHARED S std::operator+(const S&, const C*);                                                     \
    BS_SHARED S std::operator+(const C*, const S&);                                                     \
    BS_SHARED S std::operator+(S&&, const S&);                                                          \
    BS_SHARED S std::operator+(S&&, const C*);

// The functions std::map<K, V> and std::set<K> share. _Tree_val: insertion and removal of a node.
#define BS_TREE_VAL(M) std::_Tree_val<std::_Tree_simple_types<M::value_type> >
#define BS_TREE_NODE(M) std::_Tree_node<M::value_type, void*>*
#define BS_SHARED_TREE_VAL(M)                                                                           \
    BS_SHARED BS_TREE_NODE(M) BS_TREE_VAL(M)::_Insert_node(std::_Tree_id<BS_TREE_NODE(M)>,              \
                                                           BS_TREE_NODE(M)) noexcept;                   \
    BS_SHARED BS_TREE_NODE(M) BS_TREE_VAL(M)::_Extract(BS_TREE_VAL(M)::_Unchecked_const_iterator) noexcept;

#define BS_SHARED_TREE(M, TRAITS)                                                                       \
    BS_SHARED std::_Tree<TRAITS>::~_Tree() noexcept;                                                    \
    BS_SHARED M::iterator std::_Tree<TRAITS>::find(const M::key_type&);                                 \
    BS_SHARED M::const_iterator std::_Tree<TRAITS>::find(const M::key_type&) const;                     \
    BS_SHARED M::iterator std::_Tree<TRAITS>::lower_bound(const M::key_type&);                          \
    BS_SHARED M::iterator std::_Tree<TRAITS>::upper_bound(const M::key_type&);                          \
    BS_SHARED size_t std::_Tree<TRAITS>::count(const M::key_type&) const;                               \
    BS_SHARED M::iterator std::_Tree<TRAITS>::erase(M::const_iterator);                                 \
    BS_SHARED M::iterator std::_Tree<TRAITS>::erase(M::const_iterator, M::const_iterator);              \
    BS_SHARED void std::_Tree<TRAITS>::clear() noexcept;

#define BS_SHARED_MAP(M)                                                                                \
    BS_SHARED_TREE_VAL(M)                                                                               \
    BS_SHARED_TREE(M, BS_ARG(std::_Tmap_traits<M::key_type, M::mapped_type, M::key_compare,             \
                                               M::allocator_type, false>))                              \
    BS_SHARED M::iterator std::_Tree<std::_Tmap_traits<M::key_type, M::mapped_type, M::key_compare,     \
                                     M::allocator_type, false> >::erase(M::iterator);                   \
    BS_SHARED M::map();                                                                                 \
    BS_SHARED M::map(const M&);                                                                         \
    BS_SHARED M& M::operator=(const M&);                                                                \
    BS_SHARED M::mapped_type& M::operator[](const M::key_type&);                                        \
    BS_SHARED M::mapped_type& M::operator[](M::key_type&&);

#define BS_SHARED_SET(M)                                                                                \
    BS_SHARED_TREE_VAL(M)                                                                               \
    BS_SHARED_TREE(M, BS_ARG(std::_Tset_traits<M::key_type, M::key_compare, M::allocator_type, false>)) \
    BS_SHARED M::set();                                                                                 \
    BS_SHARED M::set(const M&);                                                                         \
    BS_SHARED M& M::operator=(const M&);                                                                \
    BS_SHARED std::pair<M::iterator, bool> std::_Tree<std::_Tset_traits<M::key_type, M::key_compare,    \
        M::allocator_type, false> >::insert(const M::value_type&);                                      \
    BS_SHARED std::pair<M::iterator, bool> std::_Tree<std::_Tset_traits<M::key_type, M::key_compare,    \
        M::allocator_type, false> >::insert(M::value_type&&);

// CPointerMap::insert (PointerMap.h).
#define BS_SHARED_POINTER_MAP(M)                                                                        \
    BS_SHARED_MAP(M)                                                                                    \
    BS_SHARED std::pair<M::iterator, bool> M::try_emplace(const M::key_type&, void*&&);

// CPointerMultiMap: a map with the same key has the nodes.
#define BS_SHARED_POINTER_MULTIMAP(M)                                                                   \
    BS_SHARED_TREE(M, BS_ARG(std::_Tmap_traits<M::key_type, M::mapped_type, M::key_compare,             \
                                               M::allocator_type, true>))                               \
    BS_SHARED M::iterator std::_Tree<std::_Tmap_traits<M::key_type, M::mapped_type, M::key_compare,     \
                                     M::allocator_type, true> >::erase(M::iterator);                    \
    BS_SHARED M::multimap();                                                                            \
    BS_SHARED M::multimap(const M&);                                                                    \
    BS_SHARED M& M::operator=(const M&);

#define BS_SHARED_LIST(L)                                                                               \
    BS_SHARED L::list();                                                                                \
    BS_SHARED L::list(const L&);                                                                        \
    BS_SHARED L::~list() noexcept;                                                                      \
    BS_SHARED L& L::operator=(const L&);                                                                \
    BS_SHARED void L::push_back(const L::value_type&);                                                  \
    BS_SHARED void L::push_back(L::value_type&&);                                                       \
    BS_SHARED void L::push_front(const L::value_type&);                                                 \
    BS_SHARED void L::push_front(L::value_type&&);                                                      \
    BS_SHARED void L::pop_front();                                                                      \
    BS_SHARED void L::pop_back();                                                                       \
    BS_SHARED L::iterator L::insert(L::const_iterator, const L::value_type&);                           \
    BS_SHARED L::iterator L::insert(L::const_iterator, L::value_type&&);                                \
    BS_SHARED L::iterator L::erase(L::const_iterator);                                                  \
    BS_SHARED L::iterator L::erase(L::const_iterator, L::const_iterator);                               \
    BS_SHARED void L::clear() noexcept;

#define BS_SHARED_VECTOR(T)                                                                             \
    BS_SHARED std::vector<T>::vector(const std::vector<T>&);                                            \
    BS_SHARED std::vector<T>::~vector() noexcept;                                                       \
    BS_SHARED std::vector<T>& std::vector<T>::operator=(const std::vector<T>&);                         \
    BS_SHARED std::vector<T>& std::vector<T>::operator=(std::vector<T>&&) noexcept;                     \
    BS_SHARED void std::vector<T>::push_back(const T&);                                                 \
    BS_SHARED void std::vector<T>::push_back(T&&);                                                      \
    BS_SHARED void std::vector<T>::resize(size_t);                                                      \
    BS_SHARED void std::vector<T>::resize(size_t, const T&);                                            \
    BS_SHARED void std::vector<T>::reserve(size_t);                                                     \
    BS_SHARED void std::vector<T>::clear() noexcept;                                                    \
    BS_SHARED std::vector<T>::iterator std::vector<T>::insert(std::vector<T>::const_iterator, const T&); \
    BS_SHARED std::vector<T>::iterator std::vector<T>::insert(std::vector<T>::const_iterator, T&&);     \
    BS_SHARED std::vector<T>::iterator std::vector<T>::erase(std::vector<T>::const_iterator)            \
        noexcept(std::is_nothrow_move_assignable_v<T>);                                                 \
    BS_SHARED std::vector<T>::iterator std::vector<T>::erase(std::vector<T>::const_iterator,            \
                                                             std::vector<T>::const_iterator)            \
        noexcept(std::is_nothrow_move_assignable_v<T>);

#define BS_ARG(...) __VA_ARGS__

namespace shared_stl
{
typedef std::allocator<std::_Container_proxy>   ProxyAllocator;
typedef std::_Container_proxy_ptr12<ProxyAllocator> ProxyPtr;
typedef std::map<unsigned long, void*>          MapDwordPtr;        // CPointerMap (PointerMap.h)
typedef std::map<int, void*>                    MapIntPtr;
typedef std::map<unsigned long, unsigned long>  MapDwordDword;
typedef std::map<std::string, void*>            MapStringPtr;
typedef std::map<std::wstring, void*>           MapWStringPtr;
typedef std::map<std::wstring, unsigned long>   MapWStringDword;
typedef std::map<unsigned char, void*>          MapBytePtr;
typedef std::map<unsigned short, void*>         MapWordPtr;
typedef std::map<unsigned __int64, void*>       MapQwordPtr;
typedef std::multimap<unsigned long, void*>     MultiDwordPtr;      // CPointerMultiMap
typedef std::multimap<std::string, void*>       MultiStringPtr;
typedef std::map<unsigned short, unsigned long> MapWordDword;
typedef std::map<int, unsigned long>            MapIntDword;
typedef std::map<std::string, unsigned long>    MapStringDword;
typedef std::set<unsigned long>                 SetDword;
typedef std::set<unsigned char>                 SetByte;
typedef std::list<void*>                        ListPtr;            // CPointerList (PointerList.h)
typedef std::list<unsigned long>                ListDword;
typedef std::list<std::string>                  ListString;
typedef std::list<std::wstring>                 ListWString;
}

// The memory of every container, and the block a container shares with its iterators.
BS_SHARED void* std::_Allocate<16, std::_Default_allocate_traits>(size_t);
BS_SHARED void std::_Deallocate<16>(void*, size_t) noexcept;
BS_SHARED void std::_Container_base12::_Alloc_proxy(shared_stl::ProxyAllocator&&);
BS_SHARED shared_stl::ProxyPtr::_Container_proxy_ptr12(shared_stl::ProxyAllocator&, std::_Container_base12&);
BS_SHARED shared_stl::ProxyPtr::~_Container_proxy_ptr12();
BS_SHARED void std::_Delete_plain_internal(shared_stl::ProxyAllocator&, std::_Container_proxy* const) noexcept;

BS_SHARED_STRING(std::string, char)
BS_SHARED_STRING(std::wstring, wchar_t)
BS_SHARED_POINTER_MAP(shared_stl::MapDwordPtr)
BS_SHARED_POINTER_MAP(shared_stl::MapIntPtr)
BS_SHARED_MAP(shared_stl::MapDwordDword)
BS_SHARED_POINTER_MAP(shared_stl::MapStringPtr)
BS_SHARED_POINTER_MAP(shared_stl::MapWStringPtr)
BS_SHARED_MAP(shared_stl::MapWStringDword)
BS_SHARED_POINTER_MAP(shared_stl::MapBytePtr)
BS_SHARED_POINTER_MAP(shared_stl::MapWordPtr)
BS_SHARED_POINTER_MAP(shared_stl::MapQwordPtr)
BS_SHARED_POINTER_MULTIMAP(shared_stl::MultiDwordPtr)
BS_SHARED_POINTER_MULTIMAP(shared_stl::MultiStringPtr)
BS_SHARED_MAP(shared_stl::MapWordDword)
BS_SHARED_MAP(shared_stl::MapIntDword)
BS_SHARED_MAP(shared_stl::MapStringDword)
BS_SHARED_SET(shared_stl::SetDword)
BS_SHARED_SET(shared_stl::SetByte)
BS_SHARED_LIST(shared_stl::ListPtr)
BS_SHARED_LIST(shared_stl::ListDword)
BS_SHARED_LIST(shared_stl::ListString)
BS_SHARED_LIST(shared_stl::ListWString)
BS_SHARED_VECTOR(unsigned long)
BS_SHARED_VECTOR(unsigned short)
BS_SHARED_VECTOR(unsigned char)
BS_SHARED_VECTOR(int)
BS_SHARED_VECTOR(std::string)
BS_SHARED_VECTOR(std::wstring)

#pragma warning(pop)
