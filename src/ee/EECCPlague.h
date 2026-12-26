// EECCPlague: the plague, which a unit gives to those near it (EEPlagueFunctor),
// friend or foe.
#ifndef EE_EECCPLAGUE_H
#define EE_EECCPLAGUE_H

#include "EECalamityClass.h"

class EEContagionFunctor;
class EEGraphicEffect;

class EECCPlague : public EEUnitCalamityClass {
public:
    EECCPlague();
    virtual ~EECCPlague();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual EEContagionFunctor *Slot0c();
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target);

    void FUN_004ac025(EECalamity *calamity);                    // draws its effect from who casts it to its target

    EEContagionFunctor *mFunctor;                               // 28
    EEGraphicEffect *mEffect;                                   // 2c
    EESoundObject *mSoundObject;                                // 30 (only loaded)
    EESoundObject *mSoundObject2;                               // 34 (this, too)
    S32 mDamage;                                                // 38
};

ASSERT_SIZE(EECCPlague, 0x3c);

#endif
