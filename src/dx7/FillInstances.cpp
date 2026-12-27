// What the vector of ObjectVectorInstances.cpp puts copies of an item with
// (src/dinkum/FillInstances.h).
#ifndef PORT
#define DINKUM_FILL_DEFINED

#include "../lle/GEColor.h"
#include "../lle/GEVector.h"

#include <map>

#include <FillInstances.h>

typedef std::pair<GEColor, GEVector> LightOfTile;

FillInstances::Of<LightOfTile>::Member gFill1 = FillInstances::Of<LightOfTile>::Get();

#endif
