// EECCTeleport: who casts it goes to another place, and loses a part of its hit
// points. It leaves the map a while after it has begun, and is back as long
// before the end.
#ifndef EE_EECCTELEPORT_H
#define EE_EECCTELEPORT_H

#include "EECalamityClass.h"

class EEGraphicEffect;

class EECCTeleport : public EELocationCalamityClass {
public:
    EECCTeleport();
    virtual ~EECCTeleport();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, S32 x, S32 y);

    void FUN_004ac2d8(EECalamity *calamity);                    // it's there; back where it was if it can't be
    void FUN_004ac57d(EECalamity *calamity);                    // it leaves the map
    S32 GetDistance() const { return mDistance; }               // (our name)

    // what's drawn and heard, where it was and where it's then
    EEGraphicEffect *mBeginEffect;                              // 28
    EEGraphicEffect *mEndEffect;                                // 2c
    EESoundObject *mBeginSound;                                 // 30
    EESoundObject *mEndSound;                                   // 34

    float mDamage;                                              // 38 the part of its hit points
    S32 mDistance;                                              // 3c how far from the place it may be, in tiles
    S32 mWait;                                                  // 40 milliseconds: as long as mBeginEffect
};

ASSERT_SIZE(EECCTeleport, 0x44);

#endif
