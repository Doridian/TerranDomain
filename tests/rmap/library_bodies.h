// The bodies src/dinkum/vector and map only declare, for a program that has to link
// (compare.cpp). Ours, not the library's: only what they do is the same.
#ifndef TESTS_RMAP_LIBRARY_BODIES_H
#define TESTS_RMAP_LIBRARY_BODIES_H

#include <map>
#include <vector>

enum Placement { kPlacement };
inline void *operator new(size_t, void *memory, Placement) { return memory; }
inline void operator delete(void *, void *, Placement) {}

namespace std {

template <class T, class A>
void vector<T, A>::insert(iterator at, size_type count, const T &value)
{
    size_type before = at - begin();
    size_type old = size();
    size_type i;

    if (count == 0)
        return;
    T *moved = (T *)::operator new((old + count) * 2 * sizeof(T));
    for (i = 0; i < before; i++)
        new (moved + i, kPlacement) T(mFirst[i]);
    for (i = 0; i < count; i++)
        new (moved + before + i, kPlacement) T(value);
    for (i = before; i < old; i++)
        new (moved + count + i, kPlacement) T(mFirst[i]);
    for (i = 0; i < old; i++)
        mFirst[i].~T();
    ::operator delete(mFirst);
    mFirst = moved;
    mLast = moved + old + count;
    mEnd = moved + (old + count) * 2;
}

template <class T, class A>
vector<T, A> &vector<T, A>::operator=(const vector<T, A> &other)
{
    if (this != &other) {
        size_type i;
        size_type count = other.size();
        for (i = 0; i < size(); i++)
            mFirst[i].~T();
        ::operator delete(mFirst);
        mFirst = count == 0 ? 0 : (T *)::operator new(count * sizeof(T));
        for (i = 0; i < count; i++)
            new (mFirst + i, kPlacement) T(other.mFirst[i]);
        mLast = mFirst + count;
        mEnd = mLast;
    }
    return *this;
}

// Not balanced: the tables here are small. mHead->mParent is the root, and 0
// a missing child.
template <class K, class V, class C, class A>
void tree<K, V, C, A>::Init()
{
    mHead = (Node *)operator new(sizeof(Node));
    mHead->mLeft = mHead->mRight = mHead;
    mHead->mParent = 0;
    mSize = 0;
}

template <class K, class V, class C, class A>
void tree<K, V, C, A>::clear()
{
    Node *node = mHead->mParent;
    while (node != 0) {
        Node *next = node->mLeft;
        if (next != 0) {            // the left side goes on top, until there is none
            node->mLeft = next->mRight;
            next->mRight = node;
        } else {
            next = node->mRight;
            node->mValue.~V();
            operator delete(node);
        }
        node = next;
    }
    mHead->mParent = 0;
    mSize = 0;
}

template <class K, class V, class C, class A>
void tree<K, V, C, A>::Tidy()
{
    clear();
    operator delete(mHead);
    mHead = 0;
}

template <class K, class V, class C, class A>
tree<K, V, C, A>::iterator tree<K, V, C, A>::find(const K &key) const
{
    Node *node = mHead->mParent;
    while (node != 0) {
        if (mCompare(key, node->mValue.first))
            node = node->mLeft;
        else if (mCompare(node->mValue.first, key))
            node = node->mRight;
        else
            return iterator(node);
    }
    return end();
}

template <class K, class V, class C, class A>
pair<tree<K, V, C, A>::iterator, bool> tree<K, V, C, A>::insert(const V &value)
{
    Node **at = &mHead->mParent;
    while (*at != 0) {
        if (mCompare(value.first, (*at)->mValue.first))
            at = &(*at)->mLeft;
        else if (mCompare((*at)->mValue.first, value.first))
            at = &(*at)->mRight;
        else
            return pair<iterator, bool>(iterator(*at), false);
    }
    *at = (Node *)operator new(sizeof(Node));
    (*at)->mLeft = (*at)->mRight = 0;
    new (&(*at)->mValue, kPlacement) V(value);
    mSize++;
    return pair<iterator, bool>(iterator(*at), true);
}

}

#endif
