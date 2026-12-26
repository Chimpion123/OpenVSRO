#pragma once

// stdext::hash_map / hash_multimap / hash_set / hash_multiset / hash_compare, which the originals
// have from VC++ 2005 and the current library no longer does. The names and template parameters
// (stdext::hash_map<K, V, stdext::hash_compare<K, Pr>, Alloc>) stand for the standard unordered
// containers:
// - the hash is stdext::hash_value of the key (std::hash, strings of any allocator hashed by
//   their characters), the equality the equivalence of the traits' ordering predicate
//   (!(a < b) && !(b < a)), as in hash_compare;
// - the allocator is passed on unchanged (the pooled BSLib allocators rebind like any other);
// - the iteration order is the unordered container's, not the bucket order of the originals. No
//   code may depend on it (docs/MODERNIZE.md, "Hash containers").

#include <stddef.h>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "BSLib/PointerMap.h"

namespace stdext
{

template <class K>
inline size_t hash_value(const K& key)
{
    return std::hash<K>()(key);
}

// Strings of every allocator (std::string, LString, LWString, ...): FNV-1a over the characters.
template <class C, class T, class A>
inline size_t hash_value(const std::basic_string<C, T, A>& key)
{
    const unsigned char* p = reinterpret_cast<const unsigned char*>(key.data());
    size_t n = key.size() * sizeof(C);
    size_t h = 2166136261U;
    for (size_t i = 0; i < n; ++i)
    {
        h ^= p[i];
        h *= 16777619U;
    }
    return h;
}

template <class K, class Pr = std::less<K> >
class hash_compare
{
public:
    enum
    {
        bucket_size = 1,    // the VC++ 2005 traits constants
        min_buckets = 8
    };

    hash_compare() : comp()
    {
    }

    hash_compare(Pr pred) : comp(pred)
    {
    }

    size_t operator()(const K& key) const
    {
        return hash_value(key);
    }

    bool operator()(const K& left, const K& right) const
    {
        return comp(left, right);
    }

protected:
    Pr comp;
};

namespace detail
{

// The hasher and the key equality of the unordered container, from the hash_compare traits.
template <class K, class Tr>
struct HashOf
{
    size_t operator()(const K& key) const
    {
        return Tr()(key);
    }
};

template <class K, class Tr>
struct EquivalentOf
{
    bool operator()(const K& left, const K& right) const
    {
        Tr tr;
        return !tr(left, right) && !tr(right, left);
    }
};

template <class K, class V, class Tr, class A>
struct HashMapOf
{
    typedef std::unordered_map<K, V, HashOf<K, Tr>, EquivalentOf<K, Tr>, A> Type;
};

// Hash maps of pointers share the code of one table (PointerMap.h).
template <class K, class T, class Tr, class A>
struct HashMapOf<K, T*, Tr, A>
{
    typedef typename std::allocator_traits<A>::template rebind_alloc<std::pair<const K, void*> > PtrAlloc;
    typedef CPointerMap<K, T, std::less<K>, PtrAlloc,
                    std::unordered_map<K, void*, HashOf<K, Tr>, EquivalentOf<K, Tr>, PtrAlloc> > Type;
};

} // namespace detail

template <class K, class V, class Tr = hash_compare<K, std::less<K> >,
          class A = std::allocator<std::pair<const K, V> > >
using hash_map = typename detail::HashMapOf<K, V, Tr, A>::Type;

template <class K, class V, class Tr = hash_compare<K, std::less<K> >,
          class A = std::allocator<std::pair<const K, V> > >
using hash_multimap =
    std::unordered_multimap<K, V, detail::HashOf<K, Tr>, detail::EquivalentOf<K, Tr>, A>;

template <class K, class Tr = hash_compare<K, std::less<K> >, class A = std::allocator<K> >
using hash_set = std::unordered_set<K, detail::HashOf<K, Tr>, detail::EquivalentOf<K, Tr>, A>;

template <class K, class Tr = hash_compare<K, std::less<K> >, class A = std::allocator<K> >
using hash_multiset =
    std::unordered_multiset<K, detail::HashOf<K, Tr>, detail::EquivalentOf<K, Tr>, A>;

} // namespace stdext

// One copy in PointerContainers.cpp, see CPointerTable.
template <class K>
using CPointerHash = std::unordered_map<K, void*,
    stdext::detail::HashOf<K, stdext::hash_compare<K, std::less<K> > >,
    stdext::detail::EquivalentOf<K, stdext::hash_compare<K, std::less<K> > >,
    std::allocator<std::pair<const K, void*> > >;

extern template class CPointerTable<CPointerHash<unsigned short> >;
extern template class CPointerTable<CPointerHash<unsigned long> >;
extern template class CPointerTable<CPointerHash<int> >;
extern template class CPointerTable<CPointerHash<std::string> >;
