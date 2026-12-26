// EECCVolcano: a volcano: a while after it has begun there's a building, which
// does the rest (its class throws rocks: FUN_004adb20 is where to). Who is
// where it comes up is moved aside.
#ifndef EE_EECCVOLCANO_H
#define EE_EECCVOLCANO_H

#include "EECalamityClass.h"

class EEGraphicEffect;

class EECCVolcano : public EELocationCalamityClass {
public:
    EECCVolcano();
    virtual ~EECCVolcano();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity) {}
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot2c(EECalamity *calamity);
    virtual void Slot30(EEComplexUnit *unit, S32 x, S32 y);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y);

    float FUN_004ad80e(const GE3DPoint &location);              // the highest point near a place
    bool FUN_004ad9c5(EECalamity *calamity);                    // makes the building
    void FUN_004adb20(const GE3DPoint &location, GE3DPoint &place);     // a place around another at random

    // what's drawn: first, and at the building
    EEGraphicEffect *mBeginEffect;                              // 28
    EEGraphicEffect *mUnitEffect;                               // 2c
    EEGraphicEffect *mUnitEffect2;                              // 30
    EEGraphicEffect *mUnknown34;                                // 34 NULL
    EESoundObject *mSoundObject;                                // 38 and heard

    S32 mUnknown3c;                                             // 3c field_b8
    S32 mUnknown40;                                             // 40 field_bc
    U32 mUnitClass;                                             // 44 of the building
    S32 mUnknown48;                                             // 48 field_c8
    float mFarthest;                                            // 4c tiles, of FUN_004adb20
    float mNearest;                                             // 50
};

ASSERT_SIZE(EECCVolcano, 0x54);

#endif
