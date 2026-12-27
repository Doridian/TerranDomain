// EEE3DSnow: snow. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DSNOW_H
#define EE_EEE3DSNOW_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEVector.h"
#include "EEE3DStorm.h"

#include <vector>

const U32 kEffectSnow = 61;                         // the mKind of these (our name)

class EEE3DSnowFlake {
public:
    EEE3DSnowFlake(const GE3DPoint &location, float ground, float turn);
    virtual S32 FUN_004f0a46();                     // a tick: drifts, to another side now and then

    GEVector mDrift;                                // 4
    GE3DPoint mLocation;                            // 10
    float mGround;                                  // 1c where it ends
    float mTurn;                                    // 20 in radians
};

ASSERT_SIZE(EEE3DSnowFlake, 0x24);

class EEE3DSnow : public EEE3DStorm {
public:
    EEE3DSnow(const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect);
    EEE3DSnow();
    virtual ~EEE3DSnow() {}
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    virtual void FUN_004f1aff();
    virtual S32 FUN_004efdce();                     // one flake more
    virtual S32 FUN_004f082e();                     // the flakes' tick

private:
    struct DrawnFlake {                             // (the name is ours)
        DrawnFlake(const GE3DPoint &location, float turn) : mLocation(location), mTurn(turn) {}

        GE3DPoint mLocation;
        float mTurn;
    };

    std::vector<DrawnFlake> mDrawnFlakes;           // b0 as the last tick left them, for the graphics thread
    std::vector<EEE3DSnowFlake> mFlakes;            // c0
    U32 mMadeCount;                                 // d0 how many flakes there have been
    U32 mSavedCount;                                // d4 how many to make after loading
    U32 mUnknownd8;                                 // d8

    static const float DAT_0082bd68;                // how long it takes to begin, in ms
    static const float DAT_0082bd6c;                // how much of it there is until then
    static const float DAT_0082bd70;                // how wide a flake is, in tiles
    static const float DAT_0082bd74;                // and how high
    static const float DAT_0082bd78;                // nearer to the camera than this they fade
};

ASSERT_SIZE(EEE3DSnow, 0xdc);

#endif
