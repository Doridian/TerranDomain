// EEAreaEffect: what a unit does to those around it: hides, heals, encourages
// them. It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEAREAEFFECT_H
#define EE_EEAREAEFFECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UReferenceCounter.h"

#include <stdio.h>

class EEComplexUnit;
class EEUnit;

class EEAreaEffectClass {
public:
    float GetReach() const { return mUnknown2c; }

    unsigned char mUnknown0[0x14];
    S32 mUnknown14;                     // 14
    unsigned char mUnknown18[8];
    S32 mUnknown20;                     // 20  the kind
    unsigned char mUnknown24[8];
    float mUnknown2c;                   // 2c  how far it reaches, in tiles
    unsigned char mUnknown30[0xc];
    S32 mUnknown3c;                     // 3c  the most buildings that count, for EEAEMoraleFromBuildings
};

class EEAreaEffect : public UReferenceCounter {
public:
    EEAreaEffect(EEAreaEffectClass *effectClass);
    virtual ~EEAreaEffect();
    virtual void FUN_0066353e(EEComplexUnit *unit) = 0;
    virtual void FUN_006648a8(EEUnit *unit, S32, S32);
    virtual void FUN_006648cc(EEUnit *unit);                // shows its graphic effect at a unit
    virtual void FUN_006648ef(FILE *file);                  // all of it, for the out of sync dump
    virtual S32 FUN_0066494e();                             // its share of a checksum
    virtual S32 FUN_006635e6();
    virtual float FUN_0066497b();                           // how far it reaches
    virtual bool Slot20();
    virtual void FUN_0066498f(EEComplexUnit *unit);         // mUnit
    virtual void FUN_006649a0(S32);
    virtual bool Slot2c(S32 kind, S32, S32 *value);
    virtual bool FUN_0066354c(S32 kind, S32, S32 *value);
    virtual bool Slot34(S32 kind, S32, S32 *value);
    virtual void FUN_00663565(EEComplexUnit *unit);         // it doesn't affect a unit any more
    virtual void Slot3c();
    virtual void FUN_006649af(S32);
    virtual void Slot44(S32);
    virtual void Slot48(S32, S32);

    float mUnknown8;                    // 8
    float mUnknownc;                    // c
    EEAreaEffectClass *mClass;          // 10
    EEComplexUnit *mUnit;               // 14 whose it is
    S32 mUnknown18;                     // 18
};

ASSERT_SIZE(EEAreaEffect, 0x1c);

class EEAEMorale : public EEAreaEffect {
public:
    EEAEMorale(EEAreaEffectClass *effectClass);
    virtual S32 FUN_00664202() = 0;                         // 4c how much
    virtual S32 FUN_006640ae();
};

// The morale that a town centre or capitol gives for the houses around it
class EEAEMoraleFromBuildings : public EEAEMorale {
public:
    EEAEMoraleFromBuildings(EEAreaEffectClass *effectClass);
    virtual void Slot3c();                                  // ee:0066420f: count them again
    virtual void Slot44(S32);                               // ee:00664214: counts them, if it has to
    virtual S32 FUN_00664202();                             // how many there are, as far as they count

    bool mIsOutdated;                   // 1c
    S32 mMost;                          // 20 how many count
    S32 mCount;                         // 24
};

ASSERT_SIZE(EEAEMoraleFromBuildings, 0x28);

#endif
