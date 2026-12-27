// EEE2DFire: fires on a damaged unit, the more of them the less is left of it. They
// move with the unit, burn on and on, and end when it's repaired or gone.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DFIRE_H
#define EE_EEE2DFIRE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

class SESMInstanceNode;

const U32 kEffectFire = 5;                          // the mKind of these (our name)

class EEE2DFire : public EEEffect2D {
public:
    EEE2DFire(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DFire();                                    // to be loaded
    virtual ~EEE2DFire();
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
    void FUN_004d95e3();                            // lets go of its sound
    void FUN_004d9607(SESMInstanceNode *sound);     // takes another
    void FUN_004d9f94();                            // stops it
    void FUN_004d9c6a(U32 index);                   // a picture goes on

    SESMInstanceNode *mSound;                       // 54 that of its first picture, referenced
    S32 mLastShown;                                 // 58 the last of the pictures that is drawn

    static UString DAT_008d2100;
};

ASSERT_SIZE(EEE2DFire, 0x5c);

#endif
