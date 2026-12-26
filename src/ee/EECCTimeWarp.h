// EECCTimeWarp: a unit leaves the map and comes back to the same place later. It
// can do nothing in the meantime.
#ifndef EE_EECCTIMEWARP_H
#define EE_EECCTIMEWARP_H

#include "EECalamityClass.h"

class EEGraphicEffect;

class EECCTimeWarp : public EEUnitCalamityClass {
public:
    EECCTimeWarp();
    virtual ~EECCTimeWarp();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual void Slot28(EEPlayer *player, bool used);
    virtual void Slot34(EEPlayer *player);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);
    virtual bool Slot4c(EEComplexUnit *unit, EEUnit *target);

    // draws and sounds where it leaves, or where it comes back
    void FUN_004acb8a(const GE3DPoint &location, EECalamity *calamity, bool isLeaving);
    void FUN_004acc75(EECalamity *calamity);                    // it comes back
    void FUN_004ace89(EECalamity *calamity);                    // it leaves

    // what's drawn: at first, above it when it leaves and comes back, and at it both times
    EEGraphicEffect *mBeginEffect;                              // 28
    EEGraphicEffect *mLeaveEffect;                              // 2c
    EEGraphicEffect *mReturnEffect;                             // 30
    EEGraphicEffect *mUnitEffect;                               // 34
    // and heard
    EESoundObject *mBeginSound;                                 // 38 (only loaded)
    EESoundObject *mSoundObject;                                // 3c

    S32 mDistance;                                              // 40 how far from its place it may come back, in tiles
    S32 mLeaveTime;                                             // 44 milliseconds: as long as mBeginEffect
    S32 mWait;                                                  // 48 as long as mLeaveEffect; then it's gone
};

ASSERT_SIZE(EECCTimeWarp, 0x4c);

#endif
