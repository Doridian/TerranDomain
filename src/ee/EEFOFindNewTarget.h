// EEFOFindNewTarget...: what a search for a new target takes. The classes' names
// are from RTTI; only what the unit classes need of them is here.
#ifndef EE_EEFOFINDNEWTARGET_H
#define EE_EEFOFINDNEWTARGET_H

#include "../common/StaticAssert.h"

class EEComplexUnit;
class EEUnit;

class EEFOFindNewTargetScreenBase {
public:
    virtual ~EEFOFindNewTargetScreenBase() {}
    virtual bool FUN_00623410(EEUnit *unit) = 0;            // whether it'll do
    virtual bool FUN_00623410(EEComplexUnit *unit) = 0;
};

// one that is nearer than the old one
class EEFOFindNewTargetInMeleeRange : public EEFOFindNewTargetScreenBase {
public:
    EEFOFindNewTargetInMeleeRange(EEComplexUnit *unit, EEUnit *target);
    virtual bool FUN_00623410(EEUnit *unit);
    virtual bool FUN_00623410(EEComplexUnit *unit);

private:
    EEComplexUnit *mUnit;               // 4
    EEUnit *mTarget;                    // 8
    float mDistance;                    // c
};

ASSERT_SIZE(EEFOFindNewTargetInMeleeRange, 0x10);

#endif
