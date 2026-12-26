// RTSTile: a tile of the map: the units on it and who sees it. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_RTSTILE_H
#define EE_RTSTILE_H

#include "../common/Types.h"
#include "RTSPlayer.h"

#include <vector>

class EEDoppelganger;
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

    U32 FUN_0040f478(U32 number) const { return mSeenBy[number / 2] >> (number % 2 * 16) & 0xff; }
    // whether it is of one of the two kinds of terrain that have no height (our name)
    bool GetIsFlat() const { return mTerrainType == 1 || mTerrainType == 10; }
    U32 FUN_00404c70() const { return mDoppelgangers.size(); }
    EEDoppelganger *GetDoppelganger(U32 index) const { return mDoppelgangers[index]; }
    void FUN_00516bb1(EEDoppelganger *doppelganger);    // one more is on it
    void FUN_00516d09(EEDoppelganger *doppelganger);    // one less
    void FUN_00519f4f(EEPlayer *player);        // one more unit of the player sees it
    void FUN_00519e26(EEPlayer *player);        // one less

    // whether one ever looked at it by itself (our name)
    bool GetIsSeenBy(U32 number) const { return (mSeenBy[number / 2] >> (number % 2 * 16) & 0xff) != 0; }
    U32 GetSeenBy(U32 number) const { return mSeenBy[number / 2] >> (number % 2 * 16) & 0xff; }     // (our name)
    float GetHeight() const { return mHeight; }

    U32 mTerrainType;                           // 4  a row of dbterraintype: docs/PATHFINDING.md
    RTSTileUnit *mFirstUnit;                    // 8
    U32 *mSeenBy;                               // c  16 bits for each player
    float mHeight;                              // 10
    signed char mUnknown14;                     // 14  below 0 on water, above on land?
    std::vector<EEDoppelganger *> mDoppelgangers;   // 18  what players remember here
};

#endif
