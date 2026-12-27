// EEE3DStorm: a cloud that something falls from: what rain and snow have in common. It covers a list of tiles, which
// may move. The clouds themselves aren't drawn here. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DSTORM_H
#define EE_EEE3DSTORM_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "EEEffect3D.h"

#include <vector>

class GEModel;

class EEE3DStorm : public EEEffect3D {
public:
    EEE3DStorm(U32 kind, const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect);
    EEE3DStorm(U32 kind);
    virtual ~EEE3DStorm();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot0c() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }
    virtual void Slot2c() = 0;
    virtual S32 Slot30() = 0;
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f9733() { return EEEffect::FUN_004f9733(); }
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c() = 0;
    virtual void FUN_004f1623(const U2DPoint<S32> &to, U2DRectangle<S32> &area);   // a step of all its tiles
    virtual const U2DPoint<S32> &FUN_004f18d1();        // finds its middle
    virtual void FUN_004f1a85(U2DRectangle<S32> &area); // what it covers
    virtual void FUN_004f1aff();                        // takes the effect's numbers

    const U2DPoint<S32> &GetCenter() const { return mCenter; }     // (our names)
    void SetAmount(float amount) { mAmount = amount; }  // (our name)

protected:
    friend class EEEMStorm;                             // the weather's, which has it move and end

    U32 mUnknown74;                                     // 74 0
    std::vector<U2DPoint<S32> > mTiles;                 // 78
    U2DPoint<S32> mCenter;                              // 88 the tiles' average
    GEModel *mModel;                                    // 90 referenced: one drop or flake
    float mSpeed;                                       // 94 how fast they fall, in tiles a second
    float mHeight;                                      // 98 where they come from
    float mDensity;                                     // 9c how many a tile and second
    float mAmount;                                      // a0 1: how much of that
    U32 mDuration;                                      // a4 in ms
    float mAge;                                         // a8 in ms
    bool mIsLoaded;                                     // ac just loaded: its sound has to start again
    bool mStays;                                        // ad it doesn't end
};

ASSERT_SIZE(EEE3DStorm, 0xb0);

#endif
