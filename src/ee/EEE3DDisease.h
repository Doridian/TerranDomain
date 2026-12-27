// EEE3DDisease: the sign over a unit that is ill: a model with parts that turn by themselves. It ends with the unit. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DDISEASE_H
#define EE_EEE3DDISEASE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

#include <vector>

class EEOrbital;
class SESMInstanceNode;

const U32 kEffectDisease = 35;                      // the mKind of these (our name)

class EEE3DDisease : public EEEffect3D {
public:
    EEE3DDisease(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DDisease();
    virtual ~EEE3DDisease();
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
    void FUN_004e3e60();                            // lets go of its sound
    void FUN_004e3e8a(SESMInstanceNode *sound);     // takes another
    void FUN_004e3e3b();                            // stops it

    std::vector<EEOrbital *> mOrbitals;              // 74 its own: they turn by themselves
    std::vector<float> mDrawnAngles;                // 84 theirs, as the last tick left them, for the graphics thread
    GE3DPoint mDrawnLocation;                       // 94
    float mTime;                                    // a0 since its frame began, in ms
    U32 mFrame;                                     // a4
    U32 mDrawnFrame;                                // a8
    float mAge;                                     // ac 0 to 1, the share of its time
    float mDrawnAge;                                // b0
    S32 mOrbitalCount;                              // b4
    EEGraphicObject *mGraphic;                      // b8 referenced
    SESMInstanceNode *mSound;                       // bc referenced

    // the name of its data, used by none
    static UString DAT_008d23e0;
};

ASSERT_SIZE(EEE3DDisease, 0xc0);

#endif
