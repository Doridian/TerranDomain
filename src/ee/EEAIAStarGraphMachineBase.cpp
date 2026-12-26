#include "EEAIAStarGraphMachineBase.h"

EEAIAStarGraphMachineBase::EEAIAStarGraphMachineBase(U32 id, U32 count)
    : mID(id), mSteps(0), mTurns(0), mStepsThisTurn(0), mTargetID(0), mCount(count), mIsRunning(false)
{
}
