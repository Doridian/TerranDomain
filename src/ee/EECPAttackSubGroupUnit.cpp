#include "EECPAttackSubGroupUnit.h"

void EECPAttackSubGroupUnit::FUN_00406d8f()
{
    if (mTarget != NULL)
        mTarget->FUN_004fcad3();
    mTarget = NULL;
    mUnknown78 = 0;
}

bool EECPAttackSubGroupUnit::FUN_004447a1() const
{
    return mUnknown82 || mUnit->mHitPoints == 0;
}
