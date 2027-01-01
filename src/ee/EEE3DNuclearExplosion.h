// EEE3DNuclearExplosion: two halves of a mushroom that grow and fade, and a ring that
// spreads on the ground. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DNUCLEAREXPLOSION_H
#define EE_EEE3DNUCLEAREXPLOSION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

const U32 kEffectNuclearExplosion = 40;             // the mKind of these (our name)

class EEE3DNuclearExplosion : public EEEffect3D {
public:
    EEE3DNuclearExplosion(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DNuclearExplosion();
    virtual ~EEE3DNuclearExplosion();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733() { return EEEffect3D::FUN_004f9733(); }
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    KEPT GetDrawnAge() const { return mDrawnAge; }                 // (our name)

private:
    EEGraphicObject *mGraphic;                      // 74 referenced
    float mFlashAge;                                // 78 0 to 1, of the flash's time
    float mDrawnFlashAge;                           // 7c as the last tick left it, for the graphics thread
    float mAge;                                     // 80 0 to 1, of the clouds'
    float mDrawnAge;                                // 84
    float mStep;                                    // 88 how far the texture has moved since it was last drawn
    float mDrawnStep;                               // 8c
#ifdef PORT
    float mMoved = 0.0f;                            // how far the texture has moved in all
#endif

    // the name of its data, used by none
    static UString DAT_008d2488;
};

ASSERT_SIZE(EEE3DNuclearExplosion, 0x90);

#endif
