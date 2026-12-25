// RTSTile: a tile of the map: the units on it and who sees it. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_RTSTILE_H
#define EE_RTSTILE_H

#include "../common/Types.h"
#include "RTSPlayer.h"

class EEPlayer;
class RTSUnit;

struct RTSTileUnit {
    RTSTileUnit *mPrevious;
    RTSUnit *mUnit;
    RTSTileUnit *mNext;
};

class RTSTile {
public:
    RTSTile(float height);
    virtual ~RTSTile();

    bool FUN_0051a037(RTSUnit *unit);           // whether a unit is on it
    // whether a player sees it
    bool FUN_00404a8a(RTSPlayer *player)
    {
        U32 number = player->mPlayerNumber;
        return (mSeenBy[number / 2] >> (number % 2 * 16) & 0xff) > 0 || player->mUnknown465;
    }

    void FUN_00519f4f(EEPlayer *player);        // one more unit of the player sees it
    void FUN_00519e26(EEPlayer *player);        // one less

    // whether a unit is on it
    float GetHeight() const { return mHeight; }

    U32 mTerrainType;                           // 4  a row of dbterraintype: docs/PATHFINDING.md
    RTSTileUnit *mFirstUnit;                    // 8
    U32 *mSeenBy;                               // c  16 bits for each player
    float mHeight;                              // 10
    signed char mUnknown14;                     // 14  below 0 on water, above on land?
};

#endif
