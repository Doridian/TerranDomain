// EEE2DPlasmaPulse: a glow that stays with a unit until it dies. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DPLASMAPULSE_H
#define EE_EEE2DPLASMAPULSE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

class SESMInstanceNode;

const U32 kEffectPlasmaPulse = 10;                  // the mKind of these (our name)

class EEE2DPlasmaPulse : public EEEffect2D {
public:
    EEE2DPlasmaPulse(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DPlasmaPulse();                             // to be loaded
    virtual ~EEE2DPlasmaPulse();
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
    void FUN_004dedac();                            // lets go of its sound
    void FUN_004dedd0(SESMInstanceNode *sound);     // takes another
    void FUN_004ded8a();                            // stops it

    GE3DPoint mDrawnLocation;                       // 54 as the last tick left it, for the graphics thread
    float mTime;                                    // 60 since its frame began, in ms
    U32 mFrame;                                     // 64
    U32 mDrawnFrame;                                // 68
    EEGraphicObject *mGraphic;                      // 6c referenced
    SESMInstanceNode *mSound;                       // 70 referenced

    static UString DAT_008d2260;
};

ASSERT_SIZE(EEE2DPlasmaPulse, 0x74);

#endif
