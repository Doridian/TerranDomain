// RTSTile: a tile of the map: the units on it and who sees it. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_RTSTILE_H
#define EE_RTSTILE_H

#include "../common/Types.h"
#include "RTSPlayer.h"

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

    // whether a unit is on it
    bool FUN_0051a037(RTSUnit *unit);
    float GetHeight() const { return mHeight; }

    U32 mUnitCount;                             // 4
    RTSTileUnit *mFirstUnit;                    // 8
    U32 *mSeenBy;                               // c  16 bits for each player
    float mHeight;                              // 10
    bool mUnknown14;                            // 14
};

#endif
