// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// objects, where insert calls Fill and has the destructor's call in place.
#ifndef PORT
#define DINKUM_BODIES
#define DINKUM_FILLS_CALLED
#define DINKUM_DESTROYED_IN_PLACE
#undef DINKUM_INLINE_DEEPER
#undef DINKUM_COPY_CALLED
#define DINKUM_MADE_IN_PLACE

#include "VectorInstances.h"

INSTANCES(Lines, ShallowsLine)
INSTANCES(Candidates, ShallowsCandidate)
INSTANCES(Areas, RandomMapLandArea)
INSTANCES(Forests, RandomMapForest)
INSTANCES(Strings, UString)
INSTANCES(LongLists, std::vector<S32> )
INSTANCES(PointLists, std::vector<GE2DPoint>)
INSTANCES(ClumpLists, std::vector<RandomMapClump>)

#endif
