// EEAreaEffectFunctor: what a calamity of a place does to the units there; it
// doesn't spread. EEAEExtraDamageFunctor only makes them easier to hurt.
#ifndef EE_EEAREAEFFECTFUNCTOR_H
#define EE_EEAREAEFFECTFUNCTOR_H

#include "../common/StaticAssert.h"
#include "EEContagionFunctor.h"

class EEGraphicEffect;

class EEAreaEffectFunctor : public EEContagionFunctor {
public:
    EEAreaEffectFunctor(EEGraphicEffect *placeEffect, EEGraphicEffect *unitEffect, S32 damage, U32 interval, S32 unitSet,
                        S32 damageKind);
    virtual ~EEAreaEffectFunctor();
    virtual bool FUN_004a75f6(S32 classType, U32 unitClass);
    virtual S32 Slot0c() { return mUnitSet; }
    virtual bool Slot1c() { return true; }
    virtual void Slot20(std::vector<EEComplexUnit *> &units) {}
    virtual void Slot24(float milliseconds, EECalamity *calamity);
    virtual void Slot28(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity);

    // what's drawn: where the calamity is, once for each unit, and at a unit that is hurt
    EEGraphicEffect *mPlaceEffect;      // 4
    EEGraphicEffect *mUnitEffect;       // 8

    S32 mDamage;                        // c  in a step, as a multiple of the unit's attack
    U32 mInterval;                      // 10 milliseconds of a step
    S32 mUnitSet;                       // 14 of the units it is for
    S32 mDamageKind;                    // 18
    U32 mSteps;                         // 1c in this tick
};

ASSERT_SIZE(EEAreaEffectFunctor, 0x20);

class EEAEExtraDamageFunctor : public EEAreaEffectFunctor {
public:
    EEAEExtraDamageFunctor(S32 unitSet, S32 damageKind, bool isOther);
    virtual ~EEAEExtraDamageFunctor();
    virtual void Slot28(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot2c(EEComplexUnit *unit, EECalamity *calamity);
    virtual void Slot30(EEComplexUnit *unit, float milliseconds, EECalamity *calamity) {}

    bool mIsOther;                      // 20 which of its class's graphic effects a unit shows
};

ASSERT_SIZE(EEAEExtraDamageFunctor, 0x24);

#endif
