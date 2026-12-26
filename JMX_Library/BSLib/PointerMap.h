#pragma once

#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

// CPointerMap<K, T>: std::map<K, T*> on one tree for all T.
//
// The compiler generates the whole tree of a std::map again for every value type, in every source
// that uses it, although the code for two pointer types is the same. Here the tree is a
// std::map<K, void*>, which exists once per key type; the functions below only convert the pointer
// and leave no code of their own. The iterators show the entry as std::pair<const K, T*>, as those
// of the std::map do, and the checks of the checked iterators stay in place.

#define BS_THIN __forceinline

// The functions of the tree or hash table that are more than a few instructions. They are defined
// outside the class: for the usual key types PointerContainers.cpp has the only copy of them (the
// extern templates below and in StdextHash.h), every other source just calls it.
template <class TTree>
class CPointerTable
{
public:
    typedef typename TTree::key_type        K;
    typedef typename TTree::iterator        iterator;
    typedef typename TTree::const_iterator  const_iterator;

    static constexpr bool IS_MULTI = !requires(TTree& t, const K& key) { t[key]; };
    static constexpr bool IS_ORDERED = requires(TTree& t, const K& key) { t.lower_bound(key); };

    CPointerTable();
    CPointerTable(const CPointerTable& other);
    CPointerTable(CPointerTable&& other);
    ~CPointerTable();
    CPointerTable& operator=(const CPointerTable& other);
    CPointerTable& operator=(CPointerTable&& other);

    iterator Find(const K& key);
    // A multimap adds every entry, behind those with the same key.
    std::pair<iterator, bool> Add(const K& key, void* pValue);
    void*& Get(const K& key) requires (!IS_MULTI);      // operator[]
    void*& At(const K& key) requires (!IS_MULTI);
    iterator LowerBound(const K& key) requires IS_ORDERED;
    iterator UpperBound(const K& key) requires IS_ORDERED;
    iterator Erase(const_iterator it);
    iterator Erase(const_iterator first, const_iterator last);
    size_t EraseKey(const K& key);
    void Clear();
    static void Next(iterator& it);
    static void Next(const_iterator& it);

    TTree m_tree;
};

template <class TTree> CPointerTable<TTree>::CPointerTable() {}
template <class TTree> CPointerTable<TTree>::CPointerTable(const CPointerTable& other) : m_tree(other.m_tree) {}
template <class TTree> CPointerTable<TTree>::CPointerTable(CPointerTable&& other) : m_tree(std::move(other.m_tree)) {}
template <class TTree> CPointerTable<TTree>::~CPointerTable() {}
template <class TTree> CPointerTable<TTree>& CPointerTable<TTree>::operator=(const CPointerTable& other)
{
    m_tree = other.m_tree;
    return *this;
}
template <class TTree> CPointerTable<TTree>& CPointerTable<TTree>::operator=(CPointerTable&& other)
{
    m_tree = std::move(other.m_tree);
    return *this;
}
template <class TTree> typename CPointerTable<TTree>::iterator CPointerTable<TTree>::Find(const K& key)
{
    return m_tree.find(key);
}
template <class TTree> std::pair<typename CPointerTable<TTree>::iterator, bool>
CPointerTable<TTree>::Add(const K& key, void* pValue)
{
    if constexpr (IS_MULTI)
        return std::pair<iterator, bool>(m_tree.emplace(key, pValue), true);
    else
        return m_tree.try_emplace(key, pValue);
}
template <class TTree> void*& CPointerTable<TTree>::Get(const K& key) requires (!IS_MULTI) { return m_tree[key]; }
template <class TTree> void*& CPointerTable<TTree>::At(const K& key) requires (!IS_MULTI) { return m_tree.at(key); }
template <class TTree> typename CPointerTable<TTree>::iterator
CPointerTable<TTree>::LowerBound(const K& key) requires IS_ORDERED
{
    return m_tree.lower_bound(key);
}
template <class TTree> typename CPointerTable<TTree>::iterator
CPointerTable<TTree>::UpperBound(const K& key) requires IS_ORDERED
{
    return m_tree.upper_bound(key);
}
template <class TTree> typename CPointerTable<TTree>::iterator CPointerTable<TTree>::Erase(const_iterator it)
{
    return m_tree.erase(it);
}
template <class TTree> typename CPointerTable<TTree>::iterator
CPointerTable<TTree>::Erase(const_iterator first, const_iterator last)
{
    return m_tree.erase(first, last);
}
template <class TTree> size_t CPointerTable<TTree>::EraseKey(const K& key) { return m_tree.erase(key); }
template <class TTree> void CPointerTable<TTree>::Clear() { m_tree.clear(); }
template <class TTree> void CPointerTable<TTree>::Next(iterator& it) { ++it; }
template <class TTree> void CPointerTable<TTree>::Next(const_iterator& it) { ++it; }

template <class K, class T, class Pr = std::less<K>,
          class Alloc = std::allocator<std::pair<const K, void*> >,
          class TTree = std::map<K, void*, Pr, Alloc> >
class CPointerMap
{
    static_assert(sizeof(std::pair<const K, T*>) == sizeof(std::pair<const K, void*>));

public:
    typedef K                       key_type;
    typedef T*                      mapped_type;
    typedef std::pair<const K, T*>  value_type;
    typedef Pr                      key_compare;
    typedef value_type&             reference;
    typedef const value_type&       const_reference;
    typedef size_t                  size_type;
    typedef ptrdiff_t               difference_type;

    template <class TBase, class TValue>
    class CIter
    {
    public:
        typedef std::bidirectional_iterator_tag iterator_category;
        typedef typename CPointerMap::value_type    value_type;
        typedef ptrdiff_t                       difference_type;
        typedef TValue*                         pointer;
        typedef TValue&                         reference;

        CIter() = default;
        BS_THIN CIter(const TBase& it) : m_it(it) {}
        // An iterator converts to a const_iterator.
        template <class TBase2, class TValue2,
                  class = std::enable_if_t<!std::is_same_v<TBase, TBase2> &&
                                           std::is_convertible_v<TBase2, TBase> > >
        BS_THIN CIter(const CIter<TBase2, TValue2>& it) : m_it(it.m_it) {}

        BS_THIN reference operator*() const { return reinterpret_cast<reference>(*m_it); }
        BS_THIN pointer operator->() const { return reinterpret_cast<pointer>(&*m_it); }
        BS_THIN CIter& operator++() { CPointerTable<TTree>::Next(m_it); return *this; }
        BS_THIN CIter& operator--() { --m_it; return *this; }
        BS_THIN CIter operator++(int) { CIter it(*this); ++*this; return it; }
        BS_THIN CIter operator--(int) { CIter it(*this); --m_it; return it; }

        // The two sides may be an iterator and a const_iterator.
        template <class TBase2, class TValue2>
        BS_THIN bool operator==(const CIter<TBase2, TValue2>& it) const { return m_it == it.m_it; }

        TBase m_it;
    };

    typedef CIter<typename TTree::iterator, value_type>             iterator;
    typedef CIter<typename TTree::const_iterator, const value_type> const_iterator;
    typedef std::reverse_iterator<iterator>                         reverse_iterator;
    typedef std::reverse_iterator<const_iterator>                   const_reverse_iterator;

    CPointerMap() = default;
    template <class TIter>
    CPointerMap(TIter first, TIter last) { insert(first, last); }
    CPointerMap(std::initializer_list<value_type> list) { insert(list.begin(), list.end()); }

    BS_THIN iterator begin() { return m_table.m_tree.begin(); }
    BS_THIN iterator end() { return m_table.m_tree.end(); }
    BS_THIN const_iterator begin() const { return m_table.m_tree.begin(); }
    BS_THIN const_iterator end() const { return m_table.m_tree.end(); }
    BS_THIN const_iterator cbegin() const { return m_table.m_tree.begin(); }
    BS_THIN const_iterator cend() const { return m_table.m_tree.end(); }
    reverse_iterator rbegin() { return reverse_iterator(end()); }
    reverse_iterator rend() { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }

    BS_THIN bool empty() const { return m_table.m_tree.empty(); }
    BS_THIN size_type size() const { return m_table.m_tree.size(); }
    BS_THIN void clear() { m_table.Clear(); }
    BS_THIN void swap(CPointerMap& other) { m_table.m_tree.swap(other.m_table.m_tree); }
    key_compare key_comp() const { return m_table.m_tree.key_comp(); }

    BS_THIN iterator find(const K& key) { return m_table.Find(key); }
    BS_THIN const_iterator find(const K& key) const { return const_cast<CPointerMap*>(this)->find(key); }
    BS_THIN size_type count(const K& key) const
    {
        if constexpr (CPointerTable<TTree>::IS_MULTI)
            return m_table.m_tree.count(key);
        else
            return contains(key) ? 1 : 0;
    }
    BS_THIN bool contains(const K& key) const { return find(key) != end(); }
    BS_THIN iterator lower_bound(const K& key) { return m_table.LowerBound(key); }
    BS_THIN const_iterator lower_bound(const K& key) const { return const_cast<CPointerMap*>(this)->lower_bound(key); }
    BS_THIN iterator upper_bound(const K& key) { return m_table.UpperBound(key); }
    BS_THIN const_iterator upper_bound(const K& key) const { return const_cast<CPointerMap*>(this)->upper_bound(key); }
    BS_THIN std::pair<iterator, iterator> equal_range(const K& key)
    {
        return std::pair<iterator, iterator>(lower_bound(key), upper_bound(key));
    }
    BS_THIN std::pair<const_iterator, const_iterator> equal_range(const K& key) const
    {
        return std::pair<const_iterator, const_iterator>(lower_bound(key), upper_bound(key));
    }

    // A new entry is NULL, as in a std::map. (T*&): T may be a const type, which reinterpret_cast
    // does not accept here.
    BS_THIN T*& operator[](const K& key) { return (T*&)m_table.Get(key); }
    BS_THIN T*& at(const K& key) { return (T*&)m_table.At(key); }
    BS_THIN T* at(const K& key) const { return const_cast<CPointerMap*>(this)->at(key); }

    // Any pair whose parts convert to the key and the pointer (std::make_pair, value_type).
    template <class K2, class V2>
    BS_THIN std::pair<iterator, bool> insert(const std::pair<K2, V2>& entry)
    {
        return Add(entry.first, entry.second);
    }
    template <class TIter>
    void insert(TIter first, TIter last)
    {
        for (; first != last; ++first)
            Add(first->first, first->second);
    }
    template <class K2>
    BS_THIN std::pair<iterator, bool> emplace(const K2& key, T* pValue) { return Add(key, pValue); }

    BS_THIN iterator erase(const_iterator it) { return m_table.Erase(it.m_it); }
    BS_THIN iterator erase(iterator it) { return m_table.Erase(it.m_it); }
    BS_THIN iterator erase(const_iterator first, const_iterator last)
    {
        return m_table.Erase(first.m_it, last.m_it);
    }
    BS_THIN size_type erase(const K& key) { return m_table.EraseKey(key); }

private:
    BS_THIN static void* ToVoid(T* p) { return (void*)p; }
    BS_THIN std::pair<iterator, bool> Add(const K& key, T* pValue)
    {
        const std::pair<typename TTree::iterator, bool> r = m_table.Add(key, ToVoid(pValue));
        return std::pair<iterator, bool>(r.first, r.second);
    }

    CPointerTable<TTree> m_table;
};

// CPointerMultiMap<K, T>: std::multimap<K, T*> in the same way. insert returns the pair of a map,
// the second part is always true; there is no operator[] and no at.
template <class K, class T>
using CPointerMultiMap = CPointerMap<K, T, std::less<K>, std::allocator<std::pair<const K, void*> >,
                                     std::multimap<K, void*> >;

extern template class CPointerTable<std::map<unsigned char, void*> >;
extern template class CPointerTable<std::map<unsigned short, void*> >;
extern template class CPointerTable<std::map<unsigned long, void*> >;
extern template class CPointerTable<std::map<int, void*> >;
extern template class CPointerTable<std::map<unsigned __int64, void*> >;
extern template class CPointerTable<std::map<std::string, void*> >;
extern template class CPointerTable<std::multimap<unsigned long, void*> >;
extern template class CPointerTable<std::multimap<int, void*> >;
extern template class CPointerTable<std::multimap<unsigned __int64, void*> >;
extern template class CPointerTable<std::multimap<std::string, void*> >;
