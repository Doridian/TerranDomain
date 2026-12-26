// EECCHurricane: a hurricane: a unit of its own that moves about, and hurts the
// enemies near it.
#ifndef EE_EECCHURRICANE_H
#define EE_EECCHURRICANE_H

#include "EECalamityClass.h"

class EEGraphicEffect;

class EECCHurricane : public EELocationCalamityClass {
public:
    EECCHurricane();
    virtual ~EECCHurricane();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot2c(EECalamity *calamity);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y);

    bool FUN_004aad83(EECalamity *calamity);                    // makes its unit

    // what's drawn: first, at the hurricane, and at who it hurts
    EEGraphicEffect *mBeginEffect;                              // 28
    EEGraphicEffect *mUnitEffect;                               // 2c
    EEGraphicEffect *mHitEffect;                                // 30
    EESoundObject *mSoundObject;                                // 34 and heard

    S32 mDamage;                                                // 38 in a step
    U32 mInterval;                                              // 3c milliseconds of one
    S32 mEdgeDistance;                                          // 40 how far from the map's edges it has to be, in tiles
    U32 mUnitClass;                                             // 44 of its unit
    float mReach;                                               // 48
    bool mIsOnWater;                                            // 4c only there
};

ASSERT_SIZE(EECCHurricane, 0x50);

#endif
