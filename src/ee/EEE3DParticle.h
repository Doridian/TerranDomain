// EEE3DParticle: a model that flies as it was thrown, falls, slows down, goes with the wind
// and may jump off the ground: splinters. As EEE2DParticle, whose pictures do the same.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DPARTICLE_H
#define EE_EEE3DPARTICLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UMemoryPool.h"
#include "EEEffect3D.h"

class GE3DLine;

const U32 kEffectSolidParticle = 57;                // the mKind of these (our name)

class EEE3DParticle : public EEEffect3D {
public:
    EEE3DParticle(U32 kind = kEffectSolidParticle);
    virtual ~EEE3DParticle();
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
    virtual void FUN_004f8b6c();
    virtual void FUN_004d84a5();                    // back to the pool
    static void FUN_004eb0e0(U32 perChunk, U32 maximumChunks);
    static void FUN_004eb2fe();                     // empties the pool
    // from the pool: one at a place, or that flies already
    static EEE3DParticle *FUN_004eb15d(const GE3DPoint &location, EEGraphicEffect *effect);
    static EEE3DParticle *FUN_004eb20d(const GE3DLine &path, EEGraphicEffect *effect);
    static EEE3DParticle *FUN_004eb2d2();           // one to be loaded

    float GetBrightness() const { return mBrightness; }             // (our name)

private:
    void FUN_004eb422();                            // clears it
    S32 FUN_004eb498();                             // moves it on to now

    GEVector mVelocity;                             // 74 in tiles a second
    GE3DPoint mDrawnLocation;                       // 80
    EEGraphicObject *mGraphic;                      // 8c referenced
    float mAge;                                     // 90 0 to 1, the share of its time
    float mTime;                                    // 94 since it began, in ms
    float mYaw;                                     // 98 how it's turned
    float mPitch;                                   // 9c
    float mRoll;                                    // a0
    float mBrightness;                              // a4 0 to 1
    float mLastTime;                                // a8 the game's when it was moved last
    float mDuration;                                // ac in ms
    bool mHasMoved;                                 // b0 mTransformation isn't at mDrawnLocation yet

    static UString DAT_008d24d8;                    // used by none
    static UMemoryPool<EEE3DParticle> DAT_008d2498;
};

ASSERT_SIZE(EEE3DParticle, 0xb4);

#endif
