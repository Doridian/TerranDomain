// RTSTile: the engine's part of a tile of the map: the units on it, who sees it,
// what ground it is. "RTS Engine\Map\".
#ifndef EE_RTSTILE_H
#define EE_RTSTILE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/UString.h"
#include "RTSPlayer.h"
#include "RTSUnit.h"

#include <stdio.h>

class EEPlayer;
class FSFile;
class RTSMap;

// A tile's kind of ground (mTerrainType): a row of dbterraintype
// (docs/PATHFINDING.md). These are the ones the map decides itself (our names).
enum {
    kTerrainDeepWater = 1,
    kTerrainCliff = 9,
#ifdef PORT
    kTerrainSpace = 12,                         // The Art of Conquest's
#endif

    kTerrainShallowWater = 10
};
#ifdef PORT
const float kSpaceDepth = 6.0f;                  // how far down what falls into space is seen
#endif

// A unit's place in the list of a tile's. It holds a reference to it.
class RTSTUnitList {
public:
    RTSTUnitList() { mUnit = NULL; mNext = NULL; }
    virtual ~RTSTUnitList()
    {
        if (mUnit != NULL)
            mUnit->FUN_004fcad3();
    }

    RTSUnit *mUnit;
    RTSTUnitList *mNext;
};

ASSERT_SIZE(RTSTUnitList, 0xc);

typedef RTSTUnitList RTSTileUnit;               // what it was called before its own name was found

class RTSTile {
public:
    RTSTile(float height);
    virtual ~RTSTile();
    virtual U32 FUN_00519e7b(U32 playerCount);                      // its part of the checksum
    virtual S32 FUN_00519eb8(U32 major, U32 minor, FSFile *file, U32 playerCount);     // loads it
    virtual void FUN_00519ef5(FILE *file, U32 playerCount);         // for the out of sync dump
    virtual S32 FUN_00519ff7(FSFile *file, U32 playerCount);        // saves it
    virtual void FUN_0051a04e(U32 terrainType, const U2DPoint<S32> &at, RTSMap *map);  // what ground it is
    virtual RTSTUnitList *FUN_00516bc1(RTSUnit *unit, RTSTUnitList *next) = 0;     // makes a unit's place
    virtual void FUN_00519e6a(RTSTUnitList *unit);                  // deletes it

    void FUN_00519f9e();                                            // no units any more
    void FUN_00519fc1(RTSUnit *unit);                               // takes a unit away
    bool FUN_0051a037(RTSUnit *unit);                               // whether a unit is on it
    // whether a player has explored it: the count of its units that see it never falls back to 0
    bool FUN_00404a8a(RTSPlayer *player)
    {
        U32 number = player->mPlayerNumber;
        return (mSeenBy[number / 2] >> (number % 2 * 16) & 0xff) > 0 || player->mUnknown465;
    }
    // whether more than one of a player's units do
    bool FUN_0044e46e(RTSPlayer *player)
    {
        U32 number = player->mPlayerNumber;
        return (mSeenBy[number / 2] >> (number % 2 * 16) & 0xff) > 1 || player->mUnknown465;
    }

    void FUN_0051979c(U32 count, RTSPlayer *player);                // how many see it
    void FUN_00519f4f(EEPlayer *player);                            // one more unit of the player sees it
    void FUN_00519e26(EEPlayer *player);                            // one less

    // whether one ever looked at it by itself (our name)
    bool GetIsSeenBy(U32 number) const { return (mSeenBy[number / 2] >> (number % 2 * 16) & 0xff) != 0; }
    U32 FUN_0040f478(U32 number) const { return mSeenBy[number / 2] >> (number % 2 * 16) & 0xff; }
    void AddSeenBy(U32 number, S32 count) { mSeenBy[number / 2] += count << number % 2 * 16; }      // (our name)
    KEPT GetHeight() const { return mHeight; }
    // whether it is of one of the two kinds of water (our name)
    bool GetIsFlat() const { return mTerrainType == kTerrainDeepWater || mTerrainType == kTerrainShallowWater; }

    U32 mTerrainType;                           // 4  a row of dbterraintype: docs/PATHFINDING.md
    RTSTUnitList *mFirstUnit;                   // 8
    // c  for each player 16 bits, the lower half used: 0 never seen, 1 seen before,
    // more: that many units less one see it now
    U32 *mSeenBy;
    float mHeight;                              // 10 the lowest corner's. Water stands at 0
    signed char mUnknown14;                     // 14  below 0 on water, above on land?

    // names of what is saved, used by none
    static UString DAT_009130d0;
    static UString DAT_009130b8;
    static UString DAT_009130a8;
};

ASSERT_SIZE(RTSTile, 0x18);

#endif
