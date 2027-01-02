// EEUGAttackUnit: an order to attack a unit. "Units\EEUGAttackUnit.cpp".
#ifndef EE_EEUGATTACKUNIT_H
#define EE_EEUGATTACKUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "EEUnitGoal.h"

class EEComplexUnit;
class EEUnit;

class EEUGAttackUnit : public EEUnitGoal {
public:
    EEUGAttackUnit(bool unknown1c) : EEUnitGoal(kGoalAttackUnit, unknown1c)
    {
        mTargetUnit = NULL;
        mUnknown3c = 0;
    }
    EEUGAttackUnit(EEComplexUnit *unit, EEUnit *target, bool unknown1c);
    virtual ~EEUGAttackUnit();
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_006285bf();
    virtual S32 FUN_004c2099() { return kStateCheckRange; }
    virtual void FUN_0060b380(EEComplexUnit *unit);
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_0060b3ee(U32 major, U32 minor);
    virtual void FUN_00628690(EEComplexUnit *unit);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual void FUN_004c2085(U32 value);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by);
    virtual bool FUN_004c209f(EEComplexUnit *unit);
    virtual GE3DPoint &FUN_0060b9d4();
    virtual void FUN_0060b9e8(const GE3DPoint &location);

    void FUN_0060af6f(EEComplexUnit *unit);                         // takes the gate's part that's nearest
    bool FUN_0060b175(EEComplexUnit *unit);                         // whether it's a gate that isn't open
    bool FUN_0060b1ea(EEComplexUnit *unit);                         // whether the unit can get to it
    void FUN_0060b544(EEUnit *target);                              // changes the target
    void FUN_0060b9d8();                                            // where it is now
    EEUnit *GetTargetUnit() const { return mTargetUnit; }

    static const UString sDataStringID;

    GE3DPoint mActualDestination;       // 20  "The Actual Destination"
    EEComplexUnit *mAttackingUnit;      // 2c  "The attacking unit"; its id while loading
    EEUnit *mTargetUnit;                // 30  "The target unit"; the same
    S32 mLastKnownTargetX;              // 34  "The last known target X,Y"
    S32 mLastKnownTargetY;              // 38
    S32 mUnknown3c;                     // 3c
#ifdef PORT
    bool mConquest40 = false;           // The Art of Conquest's: its crusaders convert the target, and don't fight it
#endif
};

ASSERT_SIZE(EEUGAttackUnit, 0x40);

#endif
