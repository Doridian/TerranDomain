// EEAIContinentManager: the map as the path finding sees it: continents and
// their parts. It isn't decompiled yet: this is only what units need of it.
// docs/PATHFINDING.md.
#ifndef EE_EEAICONTINENTMANAGER_H
#define EE_EEAICONTINENTMANAGER_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEAIContinent;
class EEAIPathArea;
class EEUnit;

class EEAIContinentManager {
public:
    bool IsOnMap(U32 x, U32 y) const { return x < mWidth && y < mHeight; }

    EEAIContinent *FUN_0041c537(U32 x, U32 y);                  // the continent a tile is in, or NULL
    EEAIContinent *FUN_0042c49a(EEUnit *unit);                  // that a unit is in
    EEAIPathArea *FUN_0042c4d5(EEUnit *unit);                   // the area of it that a unit is in

    unsigned char mUnknown0[0x128];
    U32 mWidth;                                                 // 128 in tiles
    U32 mHeight;                                                // 12c
};

extern EEAIContinentManager DAT_00917bc8;

#endif
