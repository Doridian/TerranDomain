// EECCMorale: a unit takes more damage while it lasts, or the other counter of
// EEComplexUnit goes up (mUnknown2c4).
#ifndef EE_EECCMORALE_H
#define EE_EECCMORALE_H

#include "EECalamityClass.h"

class EEContagionFunctor;
class EEGraphicEffect;

class EECCMorale : public EEUnitCalamityClass {
public:
    EECCMorale();
    virtual ~EECCMorale();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target);

    // what's drawn and heard while it begins, and what's heard afterwards
    EEGraphicEffect *mBeginEffect;                              // 28
    EESoundObject *mBeginSound;                                 // 2c
    EESoundObject *mSoundObject;                                // 30

    S32 mWait;                                                  // 34 milliseconds: as long as mBeginEffect
    bool mIsOther;                                              // 38 mUnknown2c4, not mUnknown2c8
};

ASSERT_SIZE(EECCMorale, 0x3c);

#endif
