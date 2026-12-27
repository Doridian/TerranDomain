// EEE2DLinearProjectile: a picture that flies straight from a weapon to what it is
// fired at. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DLINEARPROJECTILE_H
#define EE_EEE2DLINEARPROJECTILE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DLine.h"
#include "EEEffect2D.h"

const U32 kEffectLinearProjectile = 48;             // the mKind of these (our name)

class EEE2DLinearProjectile : public EEEffect2D {
public:
    EEE2DLinearProjectile(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect);
    EEE2DLinearProjectile(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect);
    EEE2DLinearProjectile();                        // to be loaded
    virtual ~EEE2DLinearProjectile();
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

private:
    GE3DLine mPath;                                 // 54 the direction is as long as the way
    GE3DPoint mDrawnLocation;                       // 6c as the last tick left it, for the graphics thread
    EEGraphicObject *mGraphic;                      // 78 referenced
    float mProgress;                                // 7c 0 to 1, the share of the way
    float mDrawnProgress;                           // 80
    float mSpeed;                                   // 84 in shares of the way for each ms
    float mTime;                                    // 88 since its frame began, in ms
    U32 mFrame;                                     // 8c
    U32 mDrawnFrame;                                // 90

    static UString DAT_008d21a0;
};

ASSERT_SIZE(EEE2DLinearProjectile, 0x94);

#endif
