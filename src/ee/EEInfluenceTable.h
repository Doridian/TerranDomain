// EEInfluenceTable: how strong each player is in each region of the map. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_EEINFLUENCETABLE_H
#define EE_EEINFLUENCETABLE_H

#include "../common/Types.h"
#include "RTSRegionTable.h"

#include <map>

class EEUnit;
class RTSMap;

class EEInfluenceTable : public RTSRegionTable<std::pair<U32, S32> > {
public:
    EEInfluenceTable(RTSMap *map, U32 playerCount);
    virtual ~EEInfluenceTable();

    void FUN_004a04fd(EEUnit *unit, S32 x, S32 y);      // a unit enters a region
    void FUN_004a056b(EEUnit *unit, S32 x, S32 y);      // and leaves it
    // how strong the others that aren't a player's friends are in some regions;
    // withNature: player 0 too
    S32 FUN_004a0651(U32 player, const U2DRectangle<S32> &regions, bool withNature);

    S32 FUN_004446ef(U32 player, const U2DPoint<S32> &tile);    // how strong a player is where a tile is
    S32 GetPower(U32 player, const U2DPoint<S32> &tile) { return FUN_004446ef(player, tile); }     // (our name)

    U32 mUnknown18;                             // 18 how many players
};

#endif
