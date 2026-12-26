// EEAEMoraleFromBuildings: a town center or a capitol encourages by the houses
// around it.
#ifndef EE_EEAEMORALEFROMBUILDINGS_H
#define EE_EEAEMORALEFROMBUILDINGS_H

#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "EEAEMorale.h"

class EEPlayer;

class EEAEMoraleFromBuildings : public EEAEMorale {
public:
    EEAEMoraleFromBuildings(EEAreaEffectTemplate *areaEffect);
    virtual void Slot3c();
    virtual void Slot44(S32 height);                        // counts them, if something has changed
    virtual S32 FUN_006640b3();

    bool mIsToCount;                    // 1c
    S32 mMost;                          // 20 the template's, more by the kind of game
    S32 mCount;                         // 24
};

ASSERT_SIZE(EEAEMoraleFromBuildings, 0x28);

// Counts a player's houses in a square of tiles, one that's in it by a part too
// (our names, here and below)
class HousesInSquare {
public:
    HousesInSquare(const U2DRectangle<S32> &area, EEPlayer *player) : mArea(area), mPlayer(player) {}

    bool operator()(EEComplexUnit *unit) const { return FUN_0066453f(unit); }
    bool FUN_0066453f(EEComplexUnit *unit) const;
    bool FUN_0066457a(EEComplexUnit *unit) const;

    U2DRectangle<S32> mArea;            // 0
    EEPlayer *mPlayer;                  // 10
};

// and those in a circle, by their first tile
class HousesInCircle {
public:
    HousesInCircle(const U2DPoint<S32> &center, EEPlayer *player, float radiusSquared)
        : mCenter(center), mPlayer(player), mRadiusSquared(radiusSquared)
    {
    }

    bool operator()(EEComplexUnit *unit) const { return FUN_00664753(unit); }
    bool FUN_00664753(EEComplexUnit *unit) const;
    bool FUN_0066478e(EEComplexUnit *unit) const;

    U2DPoint<S32> mCenter;              // 0
    EEPlayer *mPlayer;                  // 8
    float mRadiusSquared;               // c
};

#endif
