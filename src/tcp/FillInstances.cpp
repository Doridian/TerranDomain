// What the vectors of ObjectVectorInstances.cpp put copies of an item with
// (src/dinkum/FillInstances.h).
#ifndef PORT
#define DINKUM_FILL_DEFINED

#include "TCPProtocol.h"

#include <FillInstances.h>

FillInstances::Of<DetectedGame>::Member gFill1 = FillInstances::Of<DetectedGame>::Get();
FillInstances::Of<UWideString>::Member gFill2 = FillInstances::Of<UWideString>::Get();

#endif
