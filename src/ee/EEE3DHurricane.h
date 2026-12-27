// EEE3DHurricane: a hurricane: a model at its unit, with parts that turn by themselves. It grows
// when it comes and shrinks when it goes, and throws its effect's other one around.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DHURRICANE_H
#define EE_EEE3DHURRICANE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

#include <vector>

class EEOrbital;
class SESMInstanceNode;

const U32 kEffectHurricane = 36;                    // the mKind of these (our name)

class EEE3DHurricane : public EEEffect3D {
public:
    EEE3DHurricane(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DHurricane();
    virtual ~EEE3DHurricane();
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
    virtual void FUN_004e7ed2(GE3DPoint &location);   // finds a place in it for its other effect

private:
    void FUN_004e868e();                            // stops its sound
    void FUN_004e86b3();                            // lets go of it
    void FUN_004e86dd(SESMInstanceNode *sound);     // takes another

    std::vector<EEOrbital *> mOrbitals;             // 74 its own: they turn by themselves
    std::vector<float> mDrawnAngles;                // 84 theirs, as the last tick left them, for the graphics thread
    GE3DPoint mDrawnLocation;                       // 94
    float mTime;                                    // a0 since its frame began, in ms
    float mUntilOther;                              // a4 until the next of its other effect
    float mScale;                                   // a8 from 0.1 to 1
    float mDrawnScale;                              // ac
    float mAge;                                     // b0 in its durations
    U32 mFrame;                                     // b4
    U32 mDrawnFrame;                                // b8
    S32 mOrbitalCount;                              // bc
    EEGraphicObject *mGraphic;                      // c0 referenced
    SESMInstanceNode *mSound;                       // c4 referenced

    // the name of its data, used by none
    static UString DAT_008d2458;
};

ASSERT_SIZE(EEE3DHurricane, 0xc8);

#endif
