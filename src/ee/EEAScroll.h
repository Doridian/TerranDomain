// EEAScroll: the mouse at an edge of the screen moves the camera (from RTTI).
#ifndef EE_EEASCROLL_H
#define EE_EEASCROLL_H

#include "../common/StaticAssert.h"
#include "EEAction.h"
#include "../lle/GERectangle.h"
#include "../lle/TMTimer.h"

class GE2DPoint;

class EEAScroll : public EEAction {
public:
    EEAScroll();
    virtual ~EEAScroll();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    bool FUN_004051a0(const GE2DPoint &mouse);      // whether it's at an edge; then posts this

    void SetRectangle(const GERectangle &rectangle) { mRectangle = rectangle; }        // (our name)

    GERectangle mRectangle;         // c  the screen without its edges (our name)
    TMPoll mPoll;                   // 20 every 25 ms
    U32 mCount;                     // 40 1 when there's something to move
    bool mIsLeft;                   // 44 which edges the mouse is at
    bool mIsRight;                  // 45
    bool mIsTop;                    // 46
    bool mIsBottom;                 // 47
};

ASSERT_SIZE(EEAScroll, 0x48);

#endif
