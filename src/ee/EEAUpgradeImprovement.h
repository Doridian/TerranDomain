// EEAUpgradeImprovement: improves an attribute of a unit's kind, or takes that back (from RTTI).
#ifndef EE_EEAUPGRADEIMPROVEMENT_H
#define EE_EEAUPGRADEIMPROVEMENT_H

#include "../common/StaticAssert.h"
#include "EEAction.h"
#include "EEUnit.h"

class EEAUpgradeImprovement : public EEAction {
public:
    EEAUpgradeImprovement(EEUnit *unit, S32 improvement, bool isAdding, bool isOrder);     // posts itself
    virtual ~EEAUpgradeImprovement() { mUnit->FUN_004fcad3(); }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    EEUnit *mUnit;                  // c  with a reference of its own
    S32 mImprovement;               // 10
    bool mIsAdding;                 // 14
    bool mIsOrder;                  // 15 sent to all players; the scenario editor does it at once
};

ASSERT_SIZE(EEAUpgradeImprovement, 0x18);

#endif
