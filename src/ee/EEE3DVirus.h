// EEE3DVirus: the sign over a unit that a computer virus has struck: a model with turning parts
// whose texture moves. It ends with the unit. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DVIRUS_H
#define EE_EEE3DVIRUS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

#include <vector>

class EEOrbital;
class SESMInstanceNode;

const U32 kEffectVirus = 66;                        // the mKind of these (our name)

class EEE3DVirus : public EEEffect3D {
public:
    EEE3DVirus(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DVirus();
    virtual ~EEE3DVirus();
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
    void FUN_004ef319();                            // goes where its unit is
    void FUN_004e86b3();                            // lets go of its sound
    void FUN_004e86dd(SESMInstanceNode *sound);     // takes another
    void FUN_004e868e();                            // stops it

    std::vector<EEOrbital *> mOrbitals;              // 74 its own: they turn by themselves
    std::vector<float> mDrawnAngles;                // 84 theirs, as the last tick left them, for the graphics thread
    GE3DPoint mDrawnLocation;                       // 94
    float mTime;                                    // a0 since its frame began, in ms
    float mAge;                                     // a4 0 to 1, the share of its time
    float mDrawnAge;                                // a8
    float mOffset;                                  // ac of the texture, 0 to 1
    float mDrawnOffset;                             // b0
    S32 mOrbitalCount;                              // b4
    U32 mFrame;                                     // b8
    U32 mDrawnFrame;                                // bc
    EEGraphicObject *mGraphic;                      // c0 referenced
    SESMInstanceNode *mSound;                       // c4 referenced

    // the name of its data, used by none
    static UString DAT_008d25a0;
};

ASSERT_SIZE(EEE3DVirus, 0xc8);

#endif
