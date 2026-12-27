// EEE2DLightning: a flash that is only seen in the first and the third frame.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DLIGHTNING_H
#define EE_EEE2DLIGHTNING_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

class SESMInstanceNode;

const U32 kEffectLightning = 8;                     // the mKind of these (our name)

class EEE2DLightning : public EEEffect2D {
public:
    EEE2DLightning(EEUnit *unit, EEGraphicEffect *effect);
    EEE2DLightning(const GE3DPoint &location, EEGraphicEffect *effect);
    EEE2DLightning();                               // to be loaded
    virtual ~EEE2DLightning();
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
    void FUN_004dc0af();                            // lets go of its sound
    void FUN_004dc0d3(SESMInstanceNode *sound);     // takes another
    void FUN_004dc08d();                            // stops it

    float mTime;                                    // 54 since its frame began, in ms
    U32 mFrame;                                     // 58
    U32 mDrawnFrame;                                // 5c the same as the last tick left it, for the graphics thread
    EEGraphicObject *mGraphic;                      // 60 referenced
    SESMInstanceNode *mSound;                       // 64 referenced

    static UString DAT_008d2188;
};

ASSERT_SIZE(EEE2DLightning, 0x68);

#endif
