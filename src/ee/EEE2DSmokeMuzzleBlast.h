// EEE2DSmokeMuzzleBlast: smoke from the mouth of a gun: up to three clouds, one behind
// the other, that slow down. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DSMOKEMUZZLEBLAST_H
#define EE_EEE2DSMOKEMUZZLEBLAST_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

const U32 kEffectSmokeMuzzleBlast = 20;             // the mKind of these (our name)

class EEE2DSmokeMuzzleBlast : public EEEffect2D {
public:
    EEE2DSmokeMuzzleBlast(EEUnit *unit, EEUnit *target, EEGraphicEffect *effect);
    EEE2DSmokeMuzzleBlast(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect);
    EEE2DSmokeMuzzleBlast();                        // to be loaded
    virtual ~EEE2DSmokeMuzzleBlast();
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
    GEVector mDirection;                            // 54 from the weapon to the target, 1 long
    GE3DPoint mDrawnLocation;                       // 60 as the last tick left it, for the graphics thread
    EEGraphicObject *mGraphic;                      // 6c referenced
    float mTime;                                    // 70 since it began, in ms
    float mDrawnTime;                               // 74
    float mRoll;                                    // 78 how it's turned, by chance

    static UString DAT_008d22a8;
};

ASSERT_SIZE(EEE2DSmokeMuzzleBlast, 0x7c);

#endif
