// vector's operator=, a function of its own in the original, once for each type
// (docs/DECOMPILING.md, "The STL").
#ifndef PORT
#define DINKUM_ASSIGN
#undef DINKUM_INLINE_DEEPER
#define DINKUM_MADE_IN_PLACE

#include "../common/RandomMap.h"
#include "../lle/GE2DPoint.h"

#include <vector>

typedef std::vector<GE2DPoint> Points;
typedef std::vector<S32> Longs;
typedef std::vector<RandomMapClump> Clumps;

Points &(Points::*gAssignPoints)(const Points &) = &Points::operator=;
Longs &(Longs::*gAssignLongs)(const Longs &) = &Longs::operator=;
Clumps &(Clumps::*gAssignClumps)(const Clumps &) = &Clumps::operator=;

#endif
