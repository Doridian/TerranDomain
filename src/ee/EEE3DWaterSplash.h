// EEE3DWaterSplash: a model that gets wider and lower, as water where something falls
// into it. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DWATERSPLASH_H
#define EE_EEE3DWATERSPLASH_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect3D.h"

const U32 kEffectWaterSplash = 27;                  // the mKind of these (our name)

class EEE3DWaterSplash : public EEEffect3D {
public:
    EEE3DWaterSplash(const GE3DPoint &location, EEGraphicEffect *effect);
    EEE3DWaterSplash();
    virtual ~EEE3DWaterSplash();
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
    float mAge;                                     // 74 0 to 1, the share of its time
    float mDrawnAge;                                // 78 as the last tick left it, for the graphics thread
    EEGraphicObject * mGraphic;                     // 7c referenced

    static UString DAT_008d25e0;
};

ASSERT_SIZE(EEE3DWaterSplash, 0x80);

#endif
