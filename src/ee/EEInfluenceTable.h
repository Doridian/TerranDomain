// EEInfluenceTable: how strong each player is in each region of the map, by its
// units' mField_370. The computer player asks it where to go and what to avoid.
#ifndef EE_EEINFLUENCETABLE_H
#define EE_EEINFLUENCETABLE_H

#include "../common/Types.h"
#include "RTSRegionTable.h"

#include <map>

class EEUnit;
class RTSMap;

// a region has one for each player, by its number, and one for all of them
class EEInfluenceTable : public RTSRegionTable<std::pair<U32, S32> > {
public:
    EEInfluenceTable(RTSMap *map, U32 playerCount);
    virtual ~EEInfluenceTable();

    void FUN_004a02dc();                                // each region gets its players
    void FUN_004a04fd(EEUnit *unit, S32 x, S32 y);      // a unit enters a region
    void FUN_004a056b(EEUnit *unit, S32 x, S32 y);      // and leaves it
    S32 FUN_004a0389(U32 player, const U2DRectangle<S32> &regions);     // how strong a player is in some
    S32 FUN_004a03fa(U32 player, const U2DRectangle<S32> &regions);     // and all the others
    // how strong the others that aren't a player's friends are in a region;
    // withNature: player 0 too
    S32 FUN_004a05e4(U32 player, const U2DPoint<S32> &region, bool withNature);
    S32 FUN_004a0651(U32 player, const U2DRectangle<S32> &regions, bool withNature);    // the same for some

    S32 FUN_0063dad6(U32 player, const U2DRectangle<S32> &tiles)     // the same for tiles
    {
        S32 right = tiles.GetRight() / mTilesPerRegion;
        S32 bottom = tiles.GetBottom() / mTilesPerRegion;
        U2DPoint<S32> from = tiles.GetTopLeft();
        U2DRectangle<S32> regions(from.GetX() / mTilesPerRegion, from.GetY() / mTilesPerRegion, right, bottom);
        return FUN_004a03fa(player, regions);
    }
    S32 FUN_00414bcb(U32 player, const U2DPoint<S32> &region)           // how strong a player is in one
    {
        RTSRegion<std::pair<U32, S32> > *found = FUN_00414c3e(region);
        return found != NULL ? found->mUnits[player].second : 0;
    }
    S32 FUN_0048082c(U32 player, U32 x, U32 y)
    {
        RTSRegion<std::pair<U32, S32> > *found = GetUnits(x, y);
        return found != NULL ? found->mUnits[player].second : 0;
    }
    S32 FUN_004a0869(U32 player, U32 x, U32 y)                          // and all the others
    {
        RTSRegion<std::pair<U32, S32> > *found = GetUnits(x, y);
        return found != NULL ? found->mUnits[mUnknown18].second - found->mUnits[player].second : 0;
    }
    S32 FUN_004446ef(U32 player, const U2DPoint<S32> &tile)             // how strong a player is where a tile is
    {
        return FUN_00414bcb(player, FUN_0046138c(tile));
    }

    U32 mUnknown18;                             // 18 how many players
};

#endif
