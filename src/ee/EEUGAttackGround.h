// EEUGAttackGround: an order to fire at a place. "Units\EEUGAttackGround.cpp".
#ifndef EE_EEUGATTACKGROUND_H
#define EE_EEUGATTACKGROUND_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"
#include "EEUnitGoal.h"

class EEUGAttackGround : public EEUnitGoal {
public:
    EEUGAttackGround(bool unknown1c) : EEUnitGoal(kGoalAttackGround, unknown1c) {}
    EEUGAttackGround(const GE3DPoint &location, bool unknown1c) : EEUnitGoal(kGoalAttackGround, unknown1c)
    {
        mLocation.Copy(location);
    }
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_004c2099() { return kStateCheckRange; }
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual void FUN_00628690(EEComplexUnit *unit);
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by) {}
    virtual bool FUN_004c209f(EEComplexUnit *unit) { return unit->mClass->mField_dc != NULL; }

    static const UString sDataStringID;

    GE3DPoint mLocation;                // 20  "Attack Ground Location"
};

ASSERT_SIZE(EEUGAttackGround, 0x2c);

#endif
