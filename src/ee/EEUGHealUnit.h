// EEUGHealUnit: an order to heal a unit. "Units\EEUGHealUnit.cpp".
#ifndef EE_EEUGHEALUNIT_H
#define EE_EEUGHEALUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEUGLocation.h"

class EEComplexUnit;
class EEUnit;

class EEUGHealUnit : public EEUGLocation {
public:
    EEUGHealUnit(bool unknown1c);
    EEUGHealUnit(EEComplexUnit *healee, bool unknown1c);
    virtual ~EEUGHealUnit();
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_004c2099();
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_0060b3ee(U32 major, U32 minor);
    virtual void FUN_00628690(EEComplexUnit *unit) {}
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by);
    virtual bool FUN_004c209f(EEComplexUnit *unit);
    virtual void FUN_0060d7a5(EEComplexUnit *unit);

    bool FUN_00612c2f(EEComplexUnit *unit, EEComplexUnit *healee);  // whether it's near enough
    EEComplexUnit *FUN_004a9a9e() const;                            // the healee; folded with others that return their 38
    void FUN_00612de9(EEComplexUnit *healee);                       // changes the healee

    static const UString sStringID;

    EEComplexUnit *mHealee;             // 38  "Healee unit id"; its id while loading
    U32 mElapsedTime;                   // 3c  "Elasped Time in Milliseconds"
};

ASSERT_SIZE(EEUGHealUnit, 0x40);

#endif
