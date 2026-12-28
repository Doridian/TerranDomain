// The members of the library's deques that are functions of their own in the original, once for each
// type (docs/DECOMPILING.md, "The STL").
#ifndef PORT
#define DINKUM_BODIES
#define DINKUM_ASSIGN

#include "../common/Types.h"
#include "EEAirTrafficControl.h"
#include "EEComplexUnit.h"
#include "EEUnitGoal.h"

#include <deque>

typedef std::deque<EEAirTrafficRequest> Deque1;
typedef std::deque<EEUnitGoal *> Deque2;
typedef std::deque<EEWaypoint> Deque3;

// Only a class of theirs asks for a copy constructor
template <class T>
struct Copied {
    static void Make(void *at, const T &from) { new (at) T(from); }
};

#define ASSIGN(N) Deque##N &(Deque##N::*gAssign##N)(const Deque##N &) = &Deque##N::operator=;
#define COPY(N) void (*gCopy##N)(void *, const Deque##N &) = &Copied<Deque##N>::Make;
ASSIGN(1)
COPY(1)
ASSIGN(2)
ASSIGN(3)

#endif
