// EECCLeprosy: hurts the units at a place, once its effect is over; unlike the
// plague it doesn't spread (EELeprosyFunctor).
#ifndef EE_EECCLEPROSY_H
#define EE_EECCLEPROSY_H

#include "EECalamityClass.h"
#include "../lle/U2DPoint.h"

#include <vector>

class EEContagionFunctor;
class EEGraphicEffect;

class EECCLeprosy : public EELocationCalamityClass {
public:
    EECCLeprosy();
    virtual ~EECCLeprosy();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual EEContagionFunctor *Slot0c();
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y);

    void FUN_004ab5df(EECalamity *calamity, std::vector<U2DPoint<S32> > &tiles);    // the tiles it's at
    void FUN_004ab812(EECalamity *calamity);                    // draws its effect to each of them
    void FUN_004ab91b(EECalamity *calamity);                    // it catches who is there

    EEGraphicEffect *mEffect;                                   // 28 what's drawn
    EESoundObject *mSoundObject;                                // 2c and heard

    EEContagionFunctor *mFunctor;                               // 30
    S32 mDamage;                                                // 34
    U32 mWait;                                                  // 38 milliseconds: as long as mEffect
    U32 mRadius;                                                // 3c in tiles
};

ASSERT_SIZE(EECCLeprosy, 0x40);

#endif
