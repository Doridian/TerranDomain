// EECPUSFavoriteUnitsScreen: whether a unit class is one that a computer
// player can have as its favourite, or fill a group up with.
#ifndef EE_EECPUSFAVORITEUNITSSCREEN_H
#define EE_EECPUSFAVORITEUNITSSCREEN_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEUnitClass;

class EECPUSFavoriteUnitsScreen {
public:
    EECPUSFavoriteUnitsScreen(bool inAir, bool onWater, bool onLand)
        : mInAir(inAir), mOnWater(onWater), mOnLand(onLand)
    {
    }
    virtual ~EECPUSFavoriteUnitsScreen() {}

    bool FUN_0042d629(EEUnitClass *unitClass);      // of those that fly
    bool FUN_0042d732(EEUnitClass *unitClass);      // at sea
    bool FUN_0042d833(EEUnitClass *unitClass);      // on land
#ifdef PORT
    bool FightsInSpace(EEUnitClass *unitClass);     // (our name)
#endif

    bool mInAir;                        // 4    these three are never read
    bool mOnWater;                      // 5
    bool mOnLand;                       // 6
};

ASSERT_SIZE(EECPUSFavoriteUnitsScreen, 0x8);

#endif
