// EEE2DExhaustTrail: a puff of smoke that stays behind, turning and growing
// until the last frame of its texture. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DEXHAUSTTRAIL_H
#define EE_EEE2DEXHAUSTTRAIL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

const U32 kEffectExhaustTrail = 3;                  // the mKind of these (our name)

class EEE2DExhaustTrail : public EEEffect2D {
public:
    EEE2DExhaustTrail(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DExhaustTrail();                            // to be loaded
    virtual ~EEE2DExhaustTrail();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14();
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

private:
    void FUN_004d8a07(U32 index);                   // a picture goes on

    float mAngle;                                   // 54 how far it has turned
    float mDrawnAngle;                              // 58 for the graphics thread
    bool mTurnsLeft;                                // 5c which way it turns, by chance

    static UString DAT_008d20e8;
};

ASSERT_SIZE(EEE2DExhaustTrail, 0x60);

#endif
