// EEE2DVortex: a model whose parts turn, which blinks from nothing to all it is. In
// spite of its name it isn't flat. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DVORTEX_H
#define EE_EEE2DVORTEX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEEffect2D.h"

#include <vector>

class EEOrbital;

const U32 kEffectVortex = 49;                       // the mKind of these (our name)

class EEE2DVortex : public EEEffect2D {
public:
    EEE2DVortex(const GE3DPoint &location, EEGraphicEffect *effect);
    EEE2DVortex();                                  // to be loaded
    virtual ~EEE2DVortex();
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
    std::vector<EEOrbital *> mOrbitals;             // 54 its own
    std::vector<float> mDrawnAngles;                // 64 theirs, as the last tick left them, for the graphics thread
    GE3DPoint mDrawnLocation;                       // 74
    float mBlink;                                   // 80 0 to 1, again and again
    float mDrawnBlink;                              // 84
    float mUnknown88;                               // 88 not used
    float mAge;                                     // 8c 0 to 1, the share of its time
    float mDrawnAge;                                // 90
    float mUnknown94;                               // 94 these aren't used
    float mUnknown98;                               // 98
    U32 mFrame;                                     // 9c not set
    U32 mDrawnFrame;                                // a0
    S32 mOrbitalCount;                              // a4
    U32 mUnknowna8;                                 // a8 not used
    EEGraphicObject *mGraphic;                      // ac referenced
    U32 mUnknownb0;                                 // b0 not used

    static UString DAT_008d22f0;
};

ASSERT_SIZE(EEE2DVortex, 0xb4);

#endif
