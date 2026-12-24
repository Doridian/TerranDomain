// The bodies src/dinkum/vector only declares, for a program that has to link
// (compare.cpp). Ours, not the library's: only what they do is the same.
#ifndef TESTS_RMAP_VECTOR_BODIES_H
#define TESTS_RMAP_VECTOR_BODIES_H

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

}

#endif
