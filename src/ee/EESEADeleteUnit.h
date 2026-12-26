// EESEADeleteUnit: units are deleted in the scenario editor (from RTTI).
#ifndef EE_EESEADELETEUNIT_H
#define EE_EESEADELETEUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEAction.h"

class EEComplexUnit;

class EESEADeleteUnit : public EEAction {
public:
    EESEADeleteUnit(U32 player, bool isAll);        // the first of the selected ones, or all; posts itself
    EESEADeleteUnit(U32 unitID);                    // one; posts itself if it's there

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

private:
    void FUN_00596913(EEComplexUnit *unit);         // a building's other parts, too
    void FUN_00596b48(EEComplexUnit *unit);         // takes it out of what it is in

    U32 mUnitID;                    // c  -1 for selected ones (these are our names)
    U32 mPlayer;                    // 10 whose they are
    bool mIsAll;                    // 14
    bool mAreCarriedShown;          // 15 what a selected one has in it has changed
};

ASSERT_SIZE(EESEADeleteUnit, 0x18);

#endif
