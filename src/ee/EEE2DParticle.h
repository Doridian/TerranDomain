// EEE2DParticle: a picture that flies as it was thrown, falls, slows down, goes with
// the wind and may jump off the ground, for smoke, dust and splinters. They come from
// a pool, as there are many. Between ticks they are moved by the graphics thread, by
// the game's time, and the physics thread only takes over where they are.
// "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE2DPARTICLE_H
#define EE_EEE2DPARTICLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UMemoryPool.h"
#include "EEEffect2D.h"

class GE3DLine;

const U32 kEffectParticle = 46;                     // the mKind of these (our name)

class EEE2DParticle : public EEEffect2D {
public:
    EEE2DParticle(U32 kind = kEffectParticle);
    virtual ~EEE2DParticle();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18();
    virtual S32 FUN_004f8512(List *lists);
    virtual void FUN_004f8b6c();
    virtual void Slot2c() {}
    virtual S32 Slot30();
    virtual void FUN_004d84a5();                    // back to the pool
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
    static void FUN_004dda35(U32 perChunk, U32 maximumChunks);
    static void FUN_004ddd2a();                     // empties the pool
    // from the pool: one at a unit, at a place, or that flies already
    static EEE2DParticle *FUN_004ddab2(EEUnit *unit, EEGraphicEffect *effect);
    static EEE2DParticle *FUN_004ddbde(const GE3DPoint &location, EEGraphicEffect *effect);
    static EEE2DParticle *FUN_004ddc61(const GE3DLine &path, EEGraphicEffect *effect);
    static EEE2DParticle *FUN_004ddcf6();           // one to be loaded

    float GetBrightness() const { return mBrightness; }             // (our name)

private:
    void FUN_004dddfa();                            // clears it
    S32 FUN_004dde48();                             // moves it on to now

    GEVector mVelocity;                             // 54 in tiles a second
    GE3DPoint mDrawnLocation;                       // 60
    EEGraphicObject *mGraphic;                      // 6c referenced
    float mAge;                                     // 70 0 to 1, the share of its time
    float mTime;                                    // 74 since it began, in ms
    float mRoll;                                    // 78 how it's turned
    float mBrightness;                              // 7c 0 to 1
    float mLastTime;                                // 80 the game's when it was moved last
    float mDuration;                                // 84 in ms
    bool mHasMoved;                                 // 88 mLocation isn't mDrawnLocation yet

    static UString DAT_008d2248;
    static UMemoryPool<EEE2DParticle> DAT_008d2208;
};

ASSERT_SIZE(EEE2DParticle, 0x8c);

#endif
