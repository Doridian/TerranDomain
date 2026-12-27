// What the vectors of ObjectVectorInstances.cpp and PointVectorInstances.cpp put
// copies of an item with (src/dinkum/FillInstances.h).
#ifndef PORT
#define DINKUM_FILL_DEFINED

#include "Shallows.h"
#include "../common/RandomMap.h"
#include "../lle/UString.h"

#include <FillInstances.h>

FillInstances::Of<GE2DPoint>::Member gFill1 = FillInstances::Of<GE2DPoint>::Get();
FillInstances::Of<ShallowsLine>::Member gFill2 = FillInstances::Of<ShallowsLine>::Get();
FillInstances::Of<ShallowsCandidate>::Member gFill3 = FillInstances::Of<ShallowsCandidate>::Get();
FillInstances::Of<RandomMapLandArea>::Member gFill4 = FillInstances::Of<RandomMapLandArea>::Get();
FillInstances::Of<RandomMapClump>::Member gFill5 = FillInstances::Of<RandomMapClump>::Get();
FillInstances::Of<RandomMapResource>::Member gFill6 = FillInstances::Of<RandomMapResource>::Get();
FillInstances::Of<RandomMapForest>::Member gFill7 = FillInstances::Of<RandomMapForest>::Get();
FillInstances::Of<UString>::Member gFill8 = FillInstances::Of<UString>::Get();
FillInstances::Of<std::vector<S32> >::Member gFill9 = FillInstances::Of<std::vector<S32> >::Get();
FillInstances::Of<std::vector<GE2DPoint> >::Member gFill10 = FillInstances::Of<std::vector<GE2DPoint> >::Get();
FillInstances::Of<std::vector<RandomMapClump> >::Member gFill11 = FillInstances::Of<std::vector<RandomMapClump> >::Get();

#endif
