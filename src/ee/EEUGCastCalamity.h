// EEUGCastCalamity: an order to do what a priest or a prophet does. "Units\EEUGCastCalamity.cpp".
#ifndef EE_EEUGCASTCALAMITY_H
#define EE_EEUGCASTCALAMITY_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "EEUnitGoal.h"

class EEComplexUnit;
class EEUnit;

class EEUGCastCalamity : public EEUnitGoal {
public:
    EEUGCastCalamity(bool unknown1c);
    EEUGCastCalamity(EEComplexUnit *source, EEUnit *target, S32 x, S32 y, S32 calamity, bool unknown1c);
    virtual ~EEUGCastCalamity();
    virtual void FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location);
    virtual EEUnitGoal *FUN_0060a9cf();
    virtual void DumpOOSInformation(FILE *file);
    virtual S32 FUN_0060aa2a();
    virtual void FUN_0060aa52(UWideString &text);
    virtual void FUN_0060aaa1(UWideString &text);
    virtual void FUN_0060aaf0(GE3DPoint &location);
    virtual S32 FUN_004c2099();
    virtual void FUN_0060b380(EEComplexUnit *unit);
    virtual void FUN_0060ab08(EEComplexUnit *unit);
    virtual S32 FUN_006285c3(U32 major, U32 minor, FSFile &file);
    virtual S32 FUN_0060b3ee(U32 major, U32 minor);
    virtual void FUN_00628690(EEComplexUnit *unit) {}
    virtual S32 FUN_006286af(U32 major, U32 minor, FSFile &file);
    virtual bool FUN_0062871e(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by);
    virtual bool FUN_004c209f(EEComplexUnit *unit) { return true; }

    void FUN_0060e3c1(EEComplexUnit *unit);
    void FUN_0060e411(EEComplexUnit *unit);                         // casts it
    void FUN_0060e605(GE3DPoint &location);
    bool FUN_0060e793(EEComplexUnit *unit);
    EEUnit *GetTargetUnit() const { return mTargetUnit; }           // (our names)
    S32 GetCalamityType() const { return mCalamityType; }

    static const UString sDataStringID;

    EEComplexUnit *mSourceUnit;         // 20  "Source Unit ID"; its id while loading
    EEUnit *mTargetUnit;                // 24  "Target Unit ID", NULL for a place; the same
    S32 mTileX;                         // 28  "Tile X"
    S32 mTileY;                         // 2c  "Tile Y"
    S32 mCalamityType;                  // 30  "Calamity Type": its technology
};

ASSERT_SIZE(EEUGCastCalamity, 0x34);

#endif
