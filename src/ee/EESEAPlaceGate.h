// EESEAPlaceGate: gates are put into walls in the scenario editor (from RTTI).
#ifndef EE_EESEAPLACEGATE_H
#define EE_EESEAPLACEGATE_H

#include "../common/StaticAssert.h"
#include "../lle/U2DPoint.h"
#include "EEAction.h"

#include <vector>

// One gate, as FUN_006022e3 takes it (our names)
struct EEPlacedGate {
    EEPlacedGate()
    {
        mTile.SetX(0);
        mTile.SetY(0);
        mPlayer = 0;
        mTechnology = 0;
        mDirection = 0;
    }

    U2DPoint<S32> mTile;
    U32 mPlayer;
    S32 mTechnology;                // what makes it
    S32 mDirection;                 // EEUCGate.h's
};

class EESEAPlaceGate : public EEAction {
public:
    EESEAPlaceGate() {}
    virtual ~EESEAPlaceGate() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
    // adds one and posts itself, if the ghosts on the map can all be there
    virtual bool FUN_00598f3d(const U2DPoint<S32> &tile, U32 player, S32 technology, S32 direction);

private:
    std::vector<EEPlacedGate> mGates;       // c  (our name)
};

ASSERT_SIZE(EESEAPlaceGate, 0x1c);

#endif
