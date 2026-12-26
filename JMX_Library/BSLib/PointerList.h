#pragma once

#include <initializer_list>
#include <iterator>
#include <list>
#include <memory>
#include <type_traits>

#include "BSLib/PointerMap.h"

// CPointerList<T>: std::list<T*> on one std::list<void*> for all T, for the reason given in PointerMap.h.

template <class T, class Alloc = std::allocator<void*> >
class CPointerList
{
    static_assert(!std::is_function_v<T>, "a list of function pointers has to be a std::list");
    typedef std::list<void*, Alloc> TList;

public:
    typedef T*          value_type;
    typedef T*&         reference;
    typedef T* const&   const_reference;
    typedef size_t      size_type;
    typedef ptrdiff_t   difference_type;

    template <class TBase, class TRef>
    class CIter
    {
    public:
        typedef std::bidirectional_iterator_tag     iterator_category;
        typedef T*                                  value_type;
        typedef ptrdiff_t                           difference_type;
        typedef std::remove_reference_t<TRef>*      pointer;
        typedef TRef                                reference;

        CIter() = default;
        BS_THIN CIter(const TBase& it) : m_it(it) {}
        // An iterator converts to a const_iterator.
        template <class TBase2, class TRef2,
                  class = std::enable_if_t<!std::is_same_v<TBase, TBase2> &&
                                           std::is_convertible_v<TBase2, TBase> > >
        BS_THIN CIter(const CIter<TBase2, TRef2>& it) : m_it(it.m_it) {}

        // (reference): T may be a const type, which reinterpret_cast does not accept here.
        BS_THIN reference operator*() const { return (reference)*m_it; }
        BS_THIN pointer operator->() const { return &**this; }
        BS_THIN CIter& operator++() { ++m_it; return *this; }
        BS_THIN CIter& operator--() { --m_it; return *this; }
        BS_THIN CIter operator++(int) { CIter it(*this); ++m_it; return it; }
        BS_THIN CIter operator--(int) { CIter it(*this); --m_it; return it; }
        template <class TBase2, class TRef2>
        BS_THIN bool operator==(const CIter<TBase2, TRef2>& it) const { return m_it == it.m_it; }

        TBase m_it;
    };

    typedef CIter<typename TList::iterator, T*&>                iterator;
    typedef CIter<typename TList::const_iterator, T* const&>    const_iterator;
    typedef std::reverse_iterator<iterator>                     reverse_iterator;
    typedef std::reverse_iterator<const_iterator>               const_reverse_iterator;

    CPointerList() = default;
    template <class TIter, class = typename std::iterator_traits<TIter>::iterator_category>
    CPointerList(TIter first, TIter last) { insert(end(), first, last); }
    CPointerList(std::initializer_list<T*> list) { insert(end(), list.begin(), list.end()); }

    BS_THIN iterator begin() { return m_list.begin(); }
    BS_THIN iterator end() { return m_list.end(); }
    BS_THIN const_iterator begin() const { return m_list.begin(); }
    BS_THIN const_iterator end() const { return m_list.end(); }
    reverse_iterator rbegin() { return reverse_iterator(end()); }
    reverse_iterator rend() { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }

    BS_THIN bool empty() const { return m_list.empty(); }
    BS_THIN size_type size() const { return m_list.size(); }
    BS_THIN void clear() { m_list.clear(); }
    BS_THIN void swap(CPointerList& other) { m_list.swap(other.m_list); }

    BS_THIN reference front() { return (reference)m_list.front(); }
    BS_THIN reference back() { return (reference)m_list.back(); }
    BS_THIN T* front() const { return static_cast<T*>(m_list.front()); }
    BS_THIN T* back() const { return static_cast<T*>(m_list.back()); }

    BS_THIN void push_front(T* p) { m_list.push_front(ToVoid(p)); }
    BS_THIN void push_back(T* p) { m_list.push_back(ToVoid(p)); }
    BS_THIN void pop_front() { m_list.pop_front(); }
    BS_THIN void pop_back() { m_list.pop_back(); }

    BS_THIN iterator insert(const_iterator it, T* p) { return m_list.insert(it.m_it, ToVoid(p)); }
    template <class TIter, class = typename std::iterator_traits<TIter>::iterator_category>
    void insert(const_iterator it, TIter first, TIter last)
    {
        for (; first != last; ++first)
            insert(it, *first);
    }
    BS_THIN iterator erase(const_iterator it) { return m_list.erase(it.m_it); }
    BS_THIN iterator erase(const_iterator first, const_iterator last)
    {
        return m_list.erase(first.m_it, last.m_it);
    }
    BS_THIN void remove(T* p) { m_list.remove(ToVoid(p)); }
    template <class TPred>
    void remove_if(TPred pred)
    {
        m_list.remove_if([&pred](void* p) { return pred(static_cast<T*>(p)); });
    }
    BS_THIN void reverse() { m_list.reverse(); }
    template <class TPred>
    void sort(TPred pred)
    {
        m_list.sort([&pred](void* a, void* b) { return pred(static_cast<T*>(a), static_cast<T*>(b)); });
    }

    BS_THIN void splice(const_iterator it, CPointerList& other) { m_list.splice(it.m_it, other.m_list); }
    BS_THIN void splice(const_iterator it, CPointerList& other, const_iterator one)
    {
        m_list.splice(it.m_it, other.m_list, one.m_it);
    }
    BS_THIN void splice(const_iterator it, CPointerList& other, const_iterator first, const_iterator last)
    {
        m_list.splice(it.m_it, other.m_list, first.m_it, last.m_it);
    }

private:
    BS_THIN static void* ToVoid(T* p) { return const_cast<std::remove_cv_t<T>*>(p); }

    TList m_list;
};
