#include "EEAScroll.h"

#include "../lle/GE2DPoint.h"
#include "Class_0052aa81.h"
#include "EEMouse.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

EEAScroll::EEAScroll() : mPoll(25, kTimeMilliseconds, false)
{
    mIsLeft = false;
    mIsRight = false;
    mIsTop = false;
    mIsBottom = false;
    mCount = 0;
}

EEAScroll::~EEAScroll()
{
}

void EEAScroll::FUN_0040164c()
{
    float way = (DAT_00918ea8.GetSideScrollSpeed() + 0.5f) * (EEWorld::DAT_00918300.GetCamera().GetZoom() + 0.5f) * mCount * 0.25f;
    float x = 0.0f;
    float y = 0.0f;

    if (mIsLeft)
        x = -way;
    else if (mIsRight)
        x = way;
    if (mIsBottom)
        y = -way;
    else if (mIsTop)
        y = way;
    if (x != 0.0f || y != 0.0f)
        EEWorld::DAT_00918300.GetCamera().FUN_0051e2e6(x, y);
}

bool EEAScroll::FUN_004051a0(const GE2DPoint &mouse)
{
    bool isAtEdge = false;
    U32 periods = 1;

    if (mPoll.GetIsRunning())
        periods = mPoll.Poll();
    if (!gMouse->mUnknowna4) {
        if (mouse.GetX() <= mRectangle.GetLeft()) {
            isAtEdge = true;
            mIsLeft = true;
        } else {
            mIsLeft = false;
        }
        if (mouse.GetY() <= mRectangle.GetTop()) {
            isAtEdge = true;
            mIsTop = true;
        } else {
            mIsTop = false;
        }
        if (mouse.GetX() >= mRectangle.GetRight()) {
            isAtEdge = true;
            mIsRight = true;
        } else {
            mIsRight = false;
        }
        if (mouse.GetY() >= mRectangle.GetBottom()) {
            isAtEdge = true;
            mIsBottom = true;
        } else {
            mIsBottom = false;
        }
        if (isAtEdge) {
            if (periods > 0) {
                mCount = 1;
                gUserInterfaceThread->FUN_0066192f(this);
            }
            if (!mPoll.GetIsRunning())
                mPoll.Start();
            return isAtEdge;
        }
    }
    if (mPoll.GetIsRunning())
        mPoll.Stop();
    return isAtEdge;
}
