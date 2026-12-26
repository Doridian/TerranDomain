// EECCFire: fire on a building or a ship, which spreads to those near it
// (EEFireFunctor).
#ifndef EE_EECCFIRE_H
#define EE_EECCFIRE_H

#include "EECalamityClass.h"

class EEContagionFunctor;
class EEGraphicEffect;

class EECCFire : public EEUnitCalamityClass {
public:
    EECCFire();
    virtual ~EECCFire();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual EEContagionFunctor *Slot0c();
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target);

    // what's drawn, where it begins and where it spreads to, and what's heard
    EEGraphicEffect *mBeginEffect;                              // 28
    EEGraphicEffect *mSpreadEffect;                             // 2c
    EESoundObject *mSoundObject;                                // 30

    EEContagionFunctor *mFunctor;                               // 34
    S32 mFirstDamage;                                           // 38 percent of the class's hit points
    S32 mDamage;                                                // 3c
    float mReach;                                               // 40
    float mProbability;                                         // 44
};

ASSERT_SIZE(EECCFire, 0x48);

#endif
