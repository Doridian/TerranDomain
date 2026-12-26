// EESEAMoveUnit: a unit is picked up in the scenario editor, with all its parts if it is a building,
// and put somewhere else (from RTTI).
#ifndef EE_EESEAMOVEUNIT_H
#define EE_EESEAMOVEUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GETransformation.h"
#include "EEAction.h"

#include <vector>

class EEComplexUnit;
class EEUnit;

// One that is moved, or one of its parts (our names)
struct EEMovedUnit {
    GETransformation mLocation;     // 0
    EEUnit *mUnit;                  // 40 with a reference
    EEComplexUnit *mCarrier;        // 44 what it's put into, with a reference, or NULL
    S32 mTileX;                     // 48
    S32 mTileY;                     // 4c
    float mYaw;                     // 50
};

ASSERT_SIZE(EEMovedUnit, 0x54);

class EESEAMoveUnit : public EEAction {
public:
    EESEAMoveUnit();
    virtual ~EESEAMoveUnit() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    void FUN_005977a3(U32 unitID);                  // picks it up
    void FUN_00597826();                            // puts it down where its ghost is, if it can be there
    void FUN_00597a17();                            // it's deleted instead

    std::vector<EEMovedUnit> mUnits;                // c  (our name)
    bool mIsMoving;                                 // 1c it's in the player's hand (our name)
};

ASSERT_SIZE(EESEAMoveUnit, 0x20);

#endif
