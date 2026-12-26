#include "EECPAttackSubGroup.h"

#include "EECPAttackSubGroupUnit.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"

void EECPASGStats::FUN_004504c1()
{
    mAttack = 0.0f;
    mAttacking = 0;
    mHitPoints = 0;
    mRange = 0.0f;
    mMostHitPoints = 0;
    mUnknown1c = 0;
    mUnknown20 = 0;
    mSpeed = 0.0f;
    mUnknown28 = 0;
    mCount = 0;
    mWorth = 0;
    mUnknown24 = 0;
    mUnknown34 = 0;
    mUnknown38 = 0;
    mUnknown3c = 0;
    mUnknown40 = 0;
    mUnknown44 = 0;
}

void EECPASGStats::FUN_004504fd(std::vector<EECPAttackSubGroupUnit *> &units)
{
    FUN_004504c1();
    mCount = units.size();
    for (S32 i = units.size() - 1; i >= 0; i--)
        FUN_00450554(units[i]->mUnit);
}

void EECPASGStats::FUN_00450554(EEComplexUnit *unit)
{
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;

    if (unit->mCurrentGoal != NULL
        && (unit->mCurrentGoal->mKind == kGoalAttackUnit || unit->mCurrentGoal->mKind == kGoalAttackGround
            || unit->mCurrentGoal->mKind == kGoalCastCalamity))
        mAttacking++;
    mWorth += unit->mClass->mField_370;
    mAttack += upgrade->mAttack;
    mHitPoints += unit->mHitPoints;
    mMostHitPoints += upgrade->mHitPoints;
    mRange += upgrade->mRange;
    mSpeed += upgrade->mSpeed;
    if (unit->mClass->mUnknown61f)
        mUnknown3c++;
    switch (unit->mClass->mIndex) {
    case 1:
        mUnknown20++;
        break;
    case 32:
    case 480:
        mUnknown1c++;
        break;
    case 216:
        mUnknown28++;
        break;
    }
}
