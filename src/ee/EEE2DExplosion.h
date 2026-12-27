// EEE2DExplosion: pictures that go through the frames of their texture once, added
// to what is behind them. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DEXPLOSION_H
#define EE_EEE2DEXPLOSION_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

class SESMInstanceNode;

const U32 kEffectExplosion = 4;                     // the mKind of these (our name)

class EEE2DExplosion : public EEEffect2D {
public:
    EEE2DExplosion(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DExplosion();                               // to be loaded
    virtual ~EEE2DExplosion();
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
    void FUN_004d93c0(U32 index);                   // a picture goes on

    SESMInstanceNode *mSound;                       // 54 that of its first picture, referenced
};

ASSERT_SIZE(EEE2DExplosion, 0x58);

#endif
