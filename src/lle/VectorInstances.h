// What the *VectorInstances.cpp have in common: VC6 ignores `template void Vector::reserve(size_t);`,
// so pointers to the members ask for them. Nothing uses the pointers.
#ifndef LLE_VECTORINSTANCES_H
#define LLE_VECTORINSTANCES_H

#include <vector>

// Only a class of theirs asks for a copy constructor
template <class T>
struct Copied {
    static void Make(void *at, const T &from) { new (at) T(from); }
};

// for ItemN and VectorN of the file
#define INSERT(N) void (Vector##N::*gInsert##N)(Vector##N::iterator, size_t, const Item##N &) = &Vector##N::insert;
#define ASSIGN(N) Vector##N &(Vector##N::*gAssign##N)(const Vector##N &) = &Vector##N::operator=;
#define COPY(N) void (*gCopy##N)(void *, const Vector##N &) = &Copied<Vector##N>::Make;
#define RESERVE(N) void (Vector##N::*gReserve##N)(size_t) = &Vector##N::reserve;

#endif
