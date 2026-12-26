// EESEAPaintElevation: the ground is raised or lowered in the scenario editor (from RTTI).
#ifndef EE_EESEAPAINTELEVATION_H
#define EE_EESEAPAINTELEVATION_H

#include "../common/StaticAssert.h"
#include "EESEAPaint.h"

#include <deque>

// a box, with something that stays 0 (our names)
struct EEElevationBox {
    EEElevationBox() : mUnknown0(0), mLeft(0), mTop(0), mRight(0), mBottom(0) {}

    U32 mUnknown0;
    S32 mLeft;
    S32 mTop;
    S32 mRight;
    S32 mBottom;
};

class EESEAPaintElevation : public EESEAPaint {
public:
    EESEAPaintElevation(signed char height);
    virtual ~EESEAPaintElevation();

    virtual void FUN_0040164c();
    virtual bool FUN_00598362(S32 left, S32 top, S32 right, S32 bottom);

private:
    std::deque<EEElevationBox> mBoxes;      // c  (these are our names)
    std::deque<EEElevationBox> mDone;       // 20 grows with what was done, and nobody reads it
    signed char mHeight;                    // 34 the steps to raise the ground to
};

ASSERT_SIZE(EESEAPaintElevation, 0x38);

#endif
