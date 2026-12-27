// EEE3DRain: rain, with its sound and thunder. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DRAIN_H
#define EE_EEE3DRAIN_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "EEE3DStorm.h"

#include <vector>

class SESMInstanceNode;

const U32 kEffectRain = 42;                         // the mKind of these (our name)

class EEE3DRain : public EEE3DStorm {
public:
    EEE3DRain(const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect);
    EEE3DRain();
    virtual ~EEE3DRain();
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733();
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    virtual void FUN_004f1aff();
    virtual S32 FUN_004ed963();                     // one drop more
    virtual S32 FUN_004ee24b();                     // the drops' tick
    virtual S32 Slot70() { return keseOK; }
    virtual S32 FUN_004ee494(SESMInstanceNode *sound, float volume);
    virtual S32 FUN_004ee541();                     // the sounds' tick

private:
    struct Drop {                                   // (the names are ours)
        Drop(const GE3DPoint &location, float ground, float turn, bool isOnWater)
            : mLocation(location), mGround(ground), mTurn(turn), mIsOnWater(isOnWater) {}

        GE3DPoint mLocation;
        float mGround;                              // where it ends
        float mTurn;                                // in radians, but it isn't used
        bool mIsOnWater;
    };
    struct DrawnDrop {
        DrawnDrop(const GE3DPoint &location, float turn, bool isOnWater)
            : mLocation(location), mTurn(turn), mIsOnWater(isOnWater) {}

        GE3DPoint mLocation;
        float mTurn;
        bool mIsOnWater;
    };

    void FUN_004eefea();                            // stops the rain's sound
    void FUN_004ef00f();                            // and the thunder's
    void FUN_004ef034();                            // lets go of the one
    void FUN_004ef05e();                            // and the other
    void FUN_004ef088(SESMInstanceNode *sound);     // takes another one
    void FUN_004ef0af(SESMInstanceNode *sound);

    std::vector<DrawnDrop> mDrawnDrops;             // b0 as the last tick left them, for the graphics thread
    std::vector<Drop> mDrops;                       // c0
    SESMInstanceNode *mSound;                       // d0 referenced
    SESMInstanceNode *mThunder;                     // d4 referenced
    U32 mMadeCount;                                 // d8 how many drops there have been
    U32 mSavedCount;                                // dc how many to make after loading
    U32 mSoundIndex;                                // e0
    U32 mThunderIndex;                              // e4 one of the two
    U32 mOtherThunderIndex;                         // e8
    float mUntilThunder;                            // ec in ms

    static const float DAT_0082bc14;                // how long it takes to begin, in ms
    static const float DAT_0082bc18;                // how much of it there is until then
    static const float DAT_0082bc1c;                // how wide a drop is, in tiles
    static const float DAT_0082bc20;                // and how high
};

ASSERT_SIZE(EEE3DRain, 0xf0);

#endif
