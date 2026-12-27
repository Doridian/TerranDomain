// EEE2DFireTrail: a glow that stays behind something that flies and burns. It goes
// away with the wind and upwards, gets smaller or larger, and darker.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DFIRETRAIL_H
#define EE_EEE2DFIRETRAIL_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

const U32 kEffectFireTrail = 14;                    // the mKind of these (our name)

class EEE2DFireTrail : public EEEffect2D {
public:
    EEE2DFireTrail(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DFireTrail();                               // to be loaded
    virtual ~EEE2DFireTrail();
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
    GE3DPoint mDrawnLocation;                       // 54 as the last tick left it, for the graphics thread
    EEGraphicObject *mGraphic;                      // 60 referenced
    float mAge;                                     // 64 0 to 1, the share of its time
    float mDrawnAge;                                // 68
    float mRoll;                                    // 6c how it's turned, by chance

    static UString DAT_008d2118;
};

ASSERT_SIZE(EEE2DFireTrail, 0x70);

#endif
