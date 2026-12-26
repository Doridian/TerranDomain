// EESEAPlaceWall: walls are built in the scenario editor (from RTTI).
#ifndef EE_EESEAPLACEWALL_H
#define EE_EESEAPLACEWALL_H

#include "../common/StaticAssert.h"
#include "../lle/GE2DPoint.h"
#include "EEAction.h"

#include <vector>

// One wall, as FUN_00629ddb takes it (our names)
struct EEPlacedWall {
    EEPlacedWall() : mPlayer(0), mTechnology(0) {}

    GE2DPoint mStart;
    GE2DPoint mEnd;
    U32 mPlayer;
    S32 mTechnology;                // what makes it
};

class EESEAPlaceWall : public EEAction {
public:
    EESEAPlaceWall() {}
    virtual ~EESEAPlaceWall() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
    virtual bool FUN_0059a050(const GE2DPoint &start, const GE2DPoint &end, U32 player, S32 technology);  // adds one and posts itself

private:
    std::vector<EEPlacedWall> mWalls;       // c  (our name)
};

ASSERT_SIZE(EESEAPlaceWall, 0x1c);

#endif
