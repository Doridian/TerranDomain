// EECCAreaEffect: a calamity of a place that hurts all units there of a set of
// classes. It waits until its first effect is over, and catches who is there
// then. EECCAEExtraDamage makes them easier to hurt instead.
#ifndef EE_EECCAREAEFFECT_H
#define EE_EECCAREAEFFECT_H

#include "../lle/U2DPoint.h"
#include "EECalamityClass.h"

#include <vector>

class EEContagionFunctor;
class EEGraphicEffect;

class EECCAreaEffect : public EELocationCalamityClass {
public:
    EECCAreaEffect();
    virtual ~EECCAreaEffect();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual EEContagionFunctor *Slot0c();
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity) {}
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y);

    void FUN_004a9aa2(EECalamity *calamity, std::vector<U2DPoint<S32> > &tiles);    // the tiles without an area effect against it
    void FUN_004a9db7(EECalamity *calamity);                    // it catches who is there

    // what's drawn: while it begins, at its place, and at a unit
    EEGraphicEffect *mBeginEffect;                              // 28
    EEGraphicEffect *mPlaceEffect;                              // 2c
    EEGraphicEffect *mUnitEffect;                               // 30
    EESoundObject *mSoundObject;                                // 34 and what's heard

    EEContagionFunctor *mFunctor;                               // 38
    S32 mDamage;                                                // 3c
    U32 mWait;                                                  // 40 milliseconds: as long as mBeginEffect
    U32 mRadius;                                                // 44 in tiles
};

ASSERT_SIZE(EECCAreaEffect, 0x48);

#endif
