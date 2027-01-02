// EEE3DTracerBeam: a beam from a unit's weapon to another unit or a place: one model,
// stretched to the way there each tick, whose texture runs along it.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DTRACERBEAM_H
#define EE_EEE3DTRACERBEAM_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

const U32 kEffectTracerBeam = 64;                   // the mKind of these (our name)

class EEE3DTracerBeam : public EEEffect3D {
public:
    EEE3DTracerBeam(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect, U32 kind);
    EEE3DTracerBeam(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect, U32 kind);
    EEE3DTracerBeam(U32 kind);                      // to be loaded
    virtual ~EEE3DTracerBeam();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual void FUN_004f9a02(EEUnit *unit, EEUnit *other);
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

private:
    void FUN_004f295f();                            // from where to where it is now

    union {
        EEUnit *mTarget;                            // 74 referenced; NULL: mTargetPoint
        U32 mTargetID;                              //    while it's loaded, -1 without
    };
    EEGraphicObject *mGraphic;                      // 78 referenced
    GE3DPoint mTargetPoint;                         // 7c
    float mOffset;                                  // 88 of the texture along it, 0 to 1
    float mDrawnOffset;                             // 8c as the last tick left them, for the graphics thread
    float mAge;                                     // 90 0 to 1
    float mDrawnAge;                                // 94
    float mLength;                                  // 98
    float mDrawnLength;                             // 9c
    float mWidth;                                   // a0 grows to the effect's mField_b8, then is its mField_b4 again
    float mDrawnWidth;                              // a4
    bool mAges;                                     // a8 whether it ends by its time

#ifdef PORT
    bool mHasSparked = false;                       // a9 The Art of Conquest's,
    S32 mConquestac = 0;                            // ac only kept
#endif

    // the name of its data, used by none
    static UString DAT_008d2570;
};

ASSERT_SIZE(EEE3DTracerBeam, 0xac);

#endif
