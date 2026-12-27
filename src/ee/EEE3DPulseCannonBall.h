// EEE3DPulseCannonBall: a ball that flies from a unit to a place, larger and smaller
// by turns, and bursts there. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DPULSECANNONBALL_H
#define EE_EEE3DPULSECANNONBALL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DLine.h"
#include "../lle/GEColor.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

const U32 kEffectPulseCannonBall = 67;              // the mKind of these (our name)

class EEE3DPulseCannonBall : public EEEffect3D {
public:
    EEE3DPulseCannonBall(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect, U32 kind, S32);
    EEE3DPulseCannonBall(U32 kind);
    virtual ~EEE3DPulseCannonBall();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual void FUN_004f9a02(EEUnit *unit, EEUnit *other) { EEEffect::FUN_004f9a02(unit, other); }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733() { return EEEffect3D::FUN_004f9733(); }
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

private:
    GE3DLine mPath;                                 // 74 the direction is as long as the way
    GE3DPoint mDrawnLocation;                       // 8c as the last tick left it, for the graphics thread
    EEGraphicObject *mGraphic;                      // 98 referenced
    GEColor mUnknown9c;                             // 9c not used
    float mSize;                                    // a8 how large its two models are: that of the ball
    float mDrawnSize;                               // ac
    float mOtherSize;                               // b0
    float mDrawnOtherSize;                          // b4
    float mProgress;                                // b8 0 to 1 on its way, to 1.5 as it bursts
    float mDrawnProgress;                           // bc
    float mSpeed;                                   // c0

    // the name of its data, used by none
    static UString DAT_008d2508;
};

ASSERT_SIZE(EEE3DPulseCannonBall, 0xc4);

#endif
