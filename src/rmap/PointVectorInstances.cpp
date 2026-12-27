// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// objects as in ObjectVectorInstances.cpp that have one GE2DPoint, whose copying
// is inline.
#ifndef PORT
#define DINKUM_BODIES
#undef DINKUM_INLINE_DEEPER
#define DINKUM_MADE_IN_PLACE

#include "VectorInstances.h"

INSTANCES(Points, GE2DPoint)
INSTANCES(Clumps, RandomMapClump)
INSTANCES(Resources, RandomMapResource)

#endif
