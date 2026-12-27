// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// objects as in ObjectVectorInstances.cpp that have one GE2DPoint, whose copying
// is inline.
#ifndef PORT
#define DINKUM_BODIES
#define DINKUM_FILLS_CALLED
#define DINKUM_DESTROYED_IN_PLACE
#undef DINKUM_INLINE_DEEPER
#undef DINKUM_COPY_CALLED
#define DINKUM_MADE_IN_PLACE
#define DINKUM_INSERT_SPENDS DINKUM_SPEND8, size(), size(), size(), size()

#include "VectorInstances.h"

INSTANCES(Points, GE2DPoint)
INSTANCES(Clumps, RandomMapClump)
INSTANCES(Resources, RandomMapResource)

#endif
