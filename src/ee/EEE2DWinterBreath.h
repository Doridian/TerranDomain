// EEE2DWinterBreath: the breath of men and animals in the cold: up to three clouds, one
// behind the other. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DWINTERBREATH_H
#define EE_EEE2DWINTERBREATH_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

const U32 kEffectWinterBreath = 22;                 // the mKind of these (our name)

class EEE2DWinterBreath : public EEEffect2D {
public:
    EEE2DWinterBreath(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DWinterBreath();                            // to be loaded
    virtual ~EEE2DWinterBreath();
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
    // where a unit without a point for it breathes: by its class
    virtual GE3DPoint FUN_004e19f0(EEUnit *unit, U32 frame, const GETransformation &transformation);

private:
    GEVector mDirection;                            // 54 forward and down, 1 long
    GE3DPoint mDrawnLocation;                       // 60 as the last tick left it, for the graphics thread
    EEGraphicObject *mGraphic;                      // 6c referenced
    float mTime;                                    // 70 since it began, in ms
    float mDrawnTime;                               // 74
    U32 mDuration;                                  // 78 in ms, less for one who walks
    float mBrightness;                              // 7c
    float mSpeed;                                   // 80
    float mSlowDown;                                // 84 the time after which it stands, in ms
    float mRoll;                                    // 88 how it's turned, by chance

    static UString DAT_008d2320;
};

ASSERT_SIZE(EEE2DWinterBreath, 0x8c);

#endif
