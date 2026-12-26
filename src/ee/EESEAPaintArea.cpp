#include "EESEAPaintArea.h"

#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

EESEAPaintArea::EESEAPaintArea(U32 x, U32 y)
    : mFirstX(x), mFirstY(y), mLastX(x), mLastY(y)
{
    mArea = GERectangle((S32)x, (S32)y, (S32)x, (S32)y);
    gUserInterfaceThread->FUN_0066192f(this);
}

void EESEAPaintArea::FUN_0040164c()
{
    gUIManager->GetScenarioEditor()->FUN_0056dfe4(mArea);
}

void EESEAPaintArea::FUN_005980f4(U32 x, U32 y)
{
    if (mLastX != x || mLastY != y) {
        mLastX = x;
        mLastY = y;
        if (mFirstX > mLastX) {
            mArea.SetLeft(mLastX);
            mArea.SetRight(mFirstX);
        } else {
            mArea.SetLeft(mFirstX);
            mArea.SetRight(mLastX);
        }
        if (mFirstY > mLastY) {
            mArea.SetTop(mLastY);
            mArea.SetBottom(mFirstY);
        } else {
            mArea.SetTop(mFirstY);
            mArea.SetBottom(mLastY);
        }
        gUserInterfaceThread->FUN_0066192f(this);
    }
}
