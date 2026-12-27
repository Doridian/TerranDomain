// EEE3DAdditivePass: draws a unit once more with another texture, added to the unit, so
// that it shines. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DADDITIVEPASS_H
#define EE_EEE3DADDITIVEPASS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

const U32 kEffectAdditivePass = 39;                 // the mKind of these (our name)

class EEE3DAdditivePass : public EEEffect3D {
public:
    EEE3DAdditivePass(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DAdditivePass();
    virtual ~EEE3DAdditivePass();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14();
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

private:
    GETransformation mDrawnTransformation;          // 74 this and the next three are the unit's, as the last tick left them,
    U32 mDrawnFrame;                                // b4 for the graphics thread
    U32 mDrawnAnimation;                            // b8
    float mDrawnScale;                              // bc
    float mScale;                                   // c0
    EEGraphicObject * mGraphic;                     // c4 referenced: the texture
    EEGraphicObject * mUnitGraphic;                 // c8 referenced: the models

    // the name of its data, used by none
    static UString DAT_008d2338;
};

ASSERT_SIZE(EEE3DAdditivePass, 0xcc);

#endif
