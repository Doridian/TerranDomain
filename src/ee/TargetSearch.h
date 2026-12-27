// The search for a target for a unit (TargetSearch.cpp).
#ifndef EE_TARGETSEARCH_H
#define EE_TARGETSEARCH_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "DbAIUnitTargeting.h"

#include <vector>

class EEComplexUnit;
class EEPlayer;
class EEUnitClassUpgrade;

// Which row of dbaiunittargeting weighs the targets (our names)
enum TargetingRow {
    kTargetingAircraft = 0,
    kTargetingShort = 1,                        // sees at least as far as it shoots
    kTargetingLong = 2                          // shoots further
};

// A search for a target, and the best one yet. Its name isn't known.
class Class_0062ea64 {
public:
    Class_0062ea64(EEComplexUnit *unit, S32 x, S32 y, float factor);

    bool FUN_00639993(EEComplexUnit *other) const;      // whether it's a living enemy
    // counts its points: the best one is kept. Always false
    bool FUN_006399ca(EEComplexUnit *other);

    std::vector<EEComplexUnit *> mLarge;        // 0    those of more than one tile that it has had: they're in several regions
    GE2DPoint mPlace;                           // 10   the middle of mTile
    EEComplexUnit *mBest;                       // 18
    EEComplexUnit *mUnit;                       // 1c   who searches
    EEPlayer *mPlayer;                          // 20
    EEUnitClassUpgrade *mUpgrade;               // 24
    float mLineOfSight;                         // 28
    float mSpeed;                               // 2c
    float mRange;                               // 30
    float mReach;                               // 34   the range by the caller's factor
    float mReachSquared;                        // 38
    float mMinRangeSquared;                     // 3c
    float mUnknown40;                           // 40   (the greater of reach and sight, and 4 more) squared: nobody reads it
    float mFurthest;                            // 44   the greater of the two, squared
    S32 mClassType;                             // 48
    S32 mAmmoType;                              // 4c
    S32 mRow;                                   // 50   a TargetingRow
    U32 mPlayerNumber;                          // 54
    S32 mAttack;                                // 58
    U2DPoint<S32> mTile;                        // 5c   where it searches from
    S32 mSight;                                 // 64   the line of sight, rounded
    S32 mPoints;                                // 68   the best one's
    bool mCanStay;                              // 6c   it doesn't move
    bool mIsFound;                              // 6d   good enough: no more needed
    bool mUnknown6e;                            // 6e
};

ASSERT_SIZE(Class_0062ea64, 0x70);

// Goes through who is in an area, from the middle out; the vector stays empty, and
// what they give back is its size
S32 FUN_0063969a(const U2DPoint<S32> &tile, const U2DRectangle<S32> &area, std::vector<EEComplexUnit *> &units,
                 Class_0062ea64 &search);
S32 FUN_00639d7d(const GE2DPoint &place, const U2DPoint<S32> &tile, const U2DRectangle<S32> &area,
                 std::vector<EEComplexUnit *> &units, Class_0062ea64 &search);     // for aircraft

// Gives a target up that the unit doesn't get to, for another one near it, if there is one
void FUN_0062cd76(EEComplexUnit *unit, EEComplexUnit *target);

#endif
