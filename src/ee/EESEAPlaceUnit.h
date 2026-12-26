// EESEAPlaceUnit: units are put on the map in the scenario editor, or into what can carry them
// (from RTTI).
#ifndef EE_EESEAPLACEUNIT_H
#define EE_EESEAPLACEUNIT_H

#include "../common/StaticAssert.h"
#include "../lle/GETransformation.h"
#include "EEAction.h"

#include <vector>

class EEComplexUnit;

// One unit to be made (our names)
struct EEPlacedUnit {
    EEPlacedUnit() : mCarrier(NULL), mPlayer(0), mClass(0), mAnimation(0) {}

    EEComplexUnit *mCarrier;        // 0  what it is put into, with a reference, or NULL
    GETransformation mLocation;     // 4
    U32 mPlayer;                    // 44
    U32 mClass;                     // 48
    U32 mAnimation;                 // 4c a wall's piece
};

ASSERT_SIZE(EEPlacedUnit, 0x50);

class EESEAPlaceUnit : public EEAction {
public:
    EESEAPlaceUnit() {}
    virtual ~EESEAPlaceUnit() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
    virtual bool FUN_0059972a(U32 player);          // adds what the ghosts on the map show, and posts itself if there's any

private:
    std::vector<EEPlacedUnit> mUnits;       // c  (our name)
};

ASSERT_SIZE(EESEAPlaceUnit, 0x1c);

#endif
