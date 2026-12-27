// EEE2DWaterRipple: a ring on the water that gets larger and fades in its second half.
// It ends on land. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DWATERRIPPLE_H
#define EE_EEE2DWATERRIPPLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GETransformation.h"
#include "EEEffect2D.h"

const U32 kEffectWaterRipple = 34;                  // the mKind of these (our name)

class EEE2DWaterRipple : public EEEffect2D {
public:
    EEE2DWaterRipple(const GE3DPoint &location, EEGraphicEffect *effect);
    EEE2DWaterRipple(const GETransformation &transformation, EEGraphicEffect *effect);
    EEE2DWaterRipple();                             // to be loaded
    virtual ~EEE2DWaterRipple();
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
    GETransformation mTransformation;               // 54 where it is, and how it's turned (which isn't used)
    EEGraphicObject *mGraphic;                      // 94 referenced
    float mAge;                                     // 98 0 to 1, the share of its time
    float mDrawnAge;                                // 9c as the last tick left it, for the graphics thread

    static UString DAT_008d2308;
};

ASSERT_SIZE(EEE2DWaterRipple, 0xa0);

#endif
