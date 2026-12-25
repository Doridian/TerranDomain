// EEAIContinentManager: the map as the path finding sees it: continents and
// their parts. It isn't decompiled yet: this is only what units need of it.
// docs/PATHFINDING.md.
#ifndef EE_EEAICONTINENTMANAGER_H
#define EE_EEAICONTINENTMANAGER_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEAIPathArea.h"

#include "EEAIPathArea.h"
#include "EEUnit.h"

class EEAIContinent;
class EEAIPathArea;
class EEAIPathSubSector;
class EEUnit;

class EEAIContinentManager {
public:
    bool IsOnMap(U32 x, U32 y) const { return x < mWidth && y < mHeight; }

    EEAIContinent *FUN_0041c537(U32 x, U32 y);                  // the continent a tile is in, or NULL
    EEAIContinent *FUN_0042c49a(EEUnit *unit);                  // that a unit is in
    EEAIPathArea *FUN_0042c4d5(EEUnit *unit);                   // the area of it that a unit is in
    unsigned short FUN_0041e111(EEUnit *unit);                  // the id of that area, or 0
    EEAIPathArea *FUN_00425f16(const U2DPoint<S32> &tile);     // the area that a tile is in
    EEAIPathSubSector *FUN_0042c52f(U32 x, U32 y);              // the subsector that a tile is in
    unsigned short FUN_005f84d8(const U2DPoint<S32> &tile)     // the id of the tile's area, or 0
    {
        EEAIPathArea *area = FUN_00425f16(tile);
        if (area != NULL)
            return area->mID;
        return 0;
    }

    EEAIPathSubSector *FUN_0042c52f(const U2DPoint<S32> &tile) { return FUN_0042c52f(tile.GetX(), tile.GetY()); }
    EEAIPathSubSector *FUN_0042c52f(U32 x, U32 y);              // that a tile is in, or NULL
    EEAIPathArea *FUN_00425cc3(const U2DPoint<S32> &tile);      // that a tile is in, or NULL
    U16 FUN_00412f4c(U32 x, U32 y);                             // the number of the path area of a tile, 0 without
    U16 FUN_006129b1(const U2DPoint<S32> &tile)                 // the same by looking for it
    {
        EEAIPathArea *area = FUN_00425cc3(tile);
        return area != NULL ? area->mNumber : 0;
    }
    bool FUN_0061296a(EEUnit *unit, EEUnit *other)              // whether both are in the same path area
    {
        S32 y = unit->mTileY;
        S32 x = unit->mTileX;
        U16 area = FUN_00412f4c(other->GetTileX(), other->GetTileY());
        return FUN_00412f4c(x, y) == area;
    }

    unsigned char mUnknown0[0x6c];
    std::vector<EEAIPathArea *> mPathAreas;                     // 6c by their numbers
    unsigned char mUnknown7c[0xac];
    U32 mWidth;                                                 // 128 in tiles
    U32 mHeight;                                                // 12c
};

extern EEAIContinentManager DAT_00917bc8;

#endif
