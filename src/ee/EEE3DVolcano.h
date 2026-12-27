// EEE3DVolcano: a volcano that grows out of the ground, shakes, and sinks back. Its model is a finer copy of the
// ground around it. "Empire Earth\\Graphics Thread\\EEE3DVolcano.cpp".
#ifndef EE_EEE3DVOLCANO_H
#define EE_EEE3DVOLCANO_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GERectangle.h"
#include "../lle/UString.h"
#include "EEEffect3D.h"

#include <vector>

class GEModel;

const U32 kEffectVolcano = 32;                      // the mKind of these (our name)

class EEE3DVolcano : public EEEffect3D {
public:
    EEE3DVolcano(GE3DPoint location, EEGraphicEffect *effect);
    EEE3DVolcano();
    virtual ~EEE3DVolcano();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10();
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();

private:
    S32 FUN_004f494b();                             // makes the model from the ground and the picture

    std::vector<GE3DPoint> mPoints;                 // 74 the vertices, as the ground is
    std::vector<float> mHeights;                    // 84 theirs when it is grown
    GERectangle mArea;                              // 94 six tiles wide; its top is the greater y
    GE3DPoint mCenter;                              // a4
    EEGraphicObject *mGraphic;                      // b0 referenced: the texture
    GEModel *mModel;                                // b4 referenced
    float mGrown;                                   // b8 0 flat, 1 as high as it gets
    S32 mTimeLeft;                                  // bc in ms, once it is grown
    S32 mUntilShake;                                // c0 the time since the last one, in ms
    bool mIsGrown;                                  // c4
    bool mIsDrawnGrown;                             // c5 the model doesn't change any more

    // the name of its data, used by none
    static UString DAT_008d25c8;
};

ASSERT_SIZE(EEE3DVolcano, 0xc8);

#endif
