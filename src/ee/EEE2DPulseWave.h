// EEE2DPulseWave: a ring on the ground around a unit, as large as the share of its
// time that is over. It gets larger while the unit is as well as it was, and smaller
// for a while once it is hurt. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DPULSEWAVE_H
#define EE_EEE2DPULSEWAVE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

const U32 kEffectPulseWave = 47;                    // the mKind of these (our name)

class EEE2DPulseWave : public EEEffect2D {
public:
    EEE2DPulseWave(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DPulseWave();                               // to be loaded
    virtual ~EEE2DPulseWave();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

    float GetDrawnAge() const { return mDrawnAge; }                 // (our name)

private:
    EEGraphicObject *mGraphic;                      // 54 referenced
    float mAge;                                     // 58 0 to 1, the share of its time
    float mDrawnAge;                                // 5c as the last tick left it, for the graphics thread
    float mWidth;                                   // 60 0 to 1, between the effect's sizes
    float mDrawnWidth;                              // 64
    S32 mHitPoints;                                 // 68 the unit's in the last tick
    bool mIsShrinking;                              // 6c

    static UString DAT_008d2278;
};

ASSERT_SIZE(EEE2DPulseWave, 0x70);

#endif
