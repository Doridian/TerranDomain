// EEE2DShockwave: a ring on the ground that gets larger, fast at first (or slowly, by
// the effect), and fades in its second half. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DSHOCKWAVE_H
#define EE_EEE2DSHOCKWAVE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

const U32 kEffectShockwave = 18;                    // the mKind of these (our name)

class EEE2DShockwave : public EEEffect2D {
public:
    EEE2DShockwave(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DShockwave(const GE3DPoint &location, EEGraphicEffect *effect);
    EEE2DShockwave();                               // to be loaded
    virtual ~EEE2DShockwave();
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

    float GetDrawnAge() const { return mDrawnAge; }                 // (our name)

private:
    EEGraphicObject *mGraphic;                      // 54 referenced
    float mAge;                                     // 58 0 to 1, the share of its time
    float mDrawnAge;                                // 5c as the last tick left it, for the graphics thread

    static UString DAT_008d2290;
};

ASSERT_SIZE(EEE2DShockwave, 0x60);

#endif
