#include "EEAIAStarMachineBase.h"

EEAIAStarMachineBase::EEAIAStarMachineBase(U32 id)
    : mID(id), mSteps(0), mTurns(0), mStepsThisTurn(0), mNoCorners(false), mIsRunning(false)
{
}
