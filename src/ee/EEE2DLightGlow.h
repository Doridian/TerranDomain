// EEE2DLightGlow: lights of a building or a vehicle that blink: one at each of its
// model's points for them, whose name says the light's colour and when it's on.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DLIGHTGLOW_H
#define EE_EEE2DLIGHTGLOW_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEColor.h"
#include "EEEffect2D.h"

const U32 kEffectLightGlow = 13;                    // the mKind of these (our name)

// one of the lights (our names, but for the number)
struct Light_004db743 {
    Light_004db743() : mColor(1.0f, 1.0f, 1.0f) {}

    GE3DPoint mLocation;                            // 0
    GE3DPoint mDrawnLocation;                       // c  as the last tick left it, for the graphics thread
    GEColor mColor;                                 // 18
    U32 mTimeOn;                                    // 24 in ms, of
    U32 mPeriod;                                    // 28
    U32 mDelay;                                     // 2c before the first time
    bool mIsOn;                                     // 30
    bool mIsDrawnOn;                                // 31
};

ASSERT_SIZE(Light_004db743, 0x34);

class EEE2DLightGlow : public EEEffect2D {
public:
    EEE2DLightGlow(EEUnit *unit, EEGraphicEffect *effect, bool keepsUnit);
    EEE2DLightGlow();                               // to be loaded
    virtual ~EEE2DLightGlow();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    virtual S32 FUN_004db8e7();                     // moves the lights with the unit, and turns them on and off
    static void FUN_004db772(bool);                 // lets go of the model

private:
    void FUN_004dadad();                            // makes the model
    S32 FUN_004b8b21();                             // 9: nothing to draw

    Light_004db743 *mLights;                        // 54
    EEGraphicObject *mGraphic;                      // 58 referenced
    float mAge;                                     // 5c mTime as a share of the effect's; nothing reads it
    float mTime;                                    // 60 since it began, in ms
    U32 mLightCount;                                // 64
    bool mIsOutOfView;                              // 68 its lights are as they were when it was last in view

    static UString DAT_008d2168;
    static GEModel *DAT_008d2178;                   // two squares, one in the other. Nothing draws it
};

ASSERT_SIZE(EEE2DLightGlow, 0x6c);

#endif
