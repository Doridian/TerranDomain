#define U2DPOINT_INLINE
#include "EECPAttackSubGroup.h"

#include "EEAIGraphPathGoalModifiers.h"
#include "EECPAttackCommander.h"
#include "EECPAttackGroup.h"
#include "EECPAttackSubGroupUnit.h"
#include "EECPCombatManager.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEPathManager.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "UnitFunctions.h"
#include "UnitsInArea.h"

// sets the costs to zero in place, not by a call
#pragma intrinsic(memset)

// calls that take from what the compiler inlines in the rest of a function
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

// (our name) what helicopters look for
struct IsHelicopterTarget {
    IsHelicopterTarget(EECPAttackSubGroup *group, EEPlayer *player, bool isAll, bool unknownd)
        : mGroup(group), mPlayer(player), mIsAll(isAll), mUnknownd(unknownd)
    {
        mEnemy = group->mTask.GetPlayerNumber();
    }

    bool operator()(EEComplexUnit *unit) const
    {
        if (unit->mPlayer != mPlayer && unit->mHitPoints > 0)
            return FUN_004463a6(unit);
        return false;
    }
    bool FUN_004463a6(EEComplexUnit *unit) const;

    EECPAttackSubGroup *mGroup;         // 0
    EEPlayer *mPlayer;                  // 4    whose group it is
    S32 mEnemy;                         // 8    the number of whom it's to attack
    bool mIsAll;                        // c    those of his other enemies too
    bool mUnknownd;                     // d    nothing reads it
};

EECPASGHelicopter::EECPASGHelicopter(EECPAttackGroup *group, S32 kind) : EECPASGLand(group, kind)
{
}

EECPASGHelicopter::~EECPASGHelicopter()
{
}

void EECPASGHelicopter::FUN_00459ca3(EECPAttackSubGroupUnit *unit, EEComplexUnit *target, const U2DPoint<S32> &from)
{
    EECPAttackSubGroup::FUN_00459ca3(unit, target, from);
}

bool EECPASGHelicopter::FUN_0045bd56()
{
    bool isDone = EECPAttackSubGroup::FUN_0045bd56();

    FUN_0045d7bb();
    return isDone;
}

void EECPASGHelicopter::FUN_0045bfc9(std::vector<EEComplexUnit *> &units)
{
    EECPAttackSubGroup::FUN_0045bfc9(units);
    if (units.size() >= FUN_00409870() && !units.empty())
        units.pop_back();
}

void EECPASGHelicopter::Slot158(const U2DRectangle<S32> &area, bool isAll)
{
    std::vector<EEComplexUnit *> units;

    SPEND4(mUnits), SPEND4(mUnits), SPEND4(mUnits), mUnits.size(), mUnits.size(), mUnits.size();
    if (FUN_00488b73(area, units, IsHelicopterTarget(this, mUnknown190, isAll, false), true) != 0) {
        mTargets.reserve(units.size());
        for (S32 i = units.size() - 1; i >= 0; i--)
            mTargets.push_back(EECPASTargetUnit::FUN_0045b4a7(units.begin()[i]));
    }
}

bool IsHelicopterTarget::FUN_004463a6(EEComplexUnit *unit) const
{
    EEUnitClass *unitClass = unit->mClass;
    bool isSo = false;

    if (!unit->mUnknown33b
        && (((EEPlayer *)unit->mPlayer)->mPlayerNumber == mEnemy || (mIsAll && mPlayer->IsEnemy((EEPlayer *)unit->mPlayer)))
        && EEUUGetIsUnitClassTargetable(unitClass)) {
        if (unitClass->Slot54()
            && ((unitClass->mIsInSet9 && !unitClass->mUnknown61e) || unitClass->mIndex == kUnitAirportPart
                || unit->FUN_005f3487()))
            isSo = false;
        else if (!unitClass->mField_245
            || (unitClass->mAttack != 0 && unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit)) {
            isSo = true;
            // a computer player that is hard sees all
            if (unit->IsHidden() || mPlayer->mComputerPlayer->mDifficulty != 2)
                isSo = FUN_00631b64(unit, mPlayer, true);
        } else
            isSo = false;
        if (mGroup->mTask.mUnknown2c == 3 && isSo && mGroup->mTask.mTarget != NULL) {
            isSo = unit == mGroup->mTask.mTarget;
            if (!isSo) {
                EETechTreeNode *node = mGroup->mTask.mTarget->FUN_0040dce7();

                if (node != NULL) {
                    if (node->mData->mKind == kTechWonder
                        && (((EEPlayer *)unit->mPlayer)->IsEnemy((EEPlayer *)mGroup->mTask.mTarget->mPlayer)
                            || unitClass->Slot54()))
                        isSo = false;
                    else
                        isSo = true;
                }
            }
        }
    }
    return isSo;
}

void EECPASGHelicopter::Slot178(const U2DPoint<S32> &from, const U2DPoint<S32> &to)
{
    EERouteFactors factors(0.0f);

    FUN_0045b045(from, to, &factors.mForest);
    mWay.clear();
    FUN_0045a2a7();

    EEAIGPGModifierHelicopterAttackSubGroupRoutePlanner *modifier =
        new EEAIGPGModifierHelicopterAttackSubGroupRoutePlanner(this, factors);

    mSearch = DAT_00917d00.FUN_004a15e7(mPlayer->GetPlayerNumber(), from, to, mPassable, 2, -1, modifier, false);
    mPlayer->mCombatManager->mAttackCommander->mUpdated++;
    modifier->Dereference();
}

void EECPASGHelicopter::FUN_0045b045(const U2DPoint<S32> &from, const U2DPoint<S32> &to, float *costs)
{
    memset(costs, 0, kWayCosts * sizeof(float));
}

float EECPASGHelicopter::SlotAC()
{
    return mUnknown190 != NULL ? mUnknown190->mGuardHighGroundShare * 1.15f : 0.0f;    // more than those on land
}

#ifndef PORT
// Asks for the copy that the original calls where ours has it inline. Nothing uses the pointer.
bool (IsHelicopterTarget::*gIsHelicopterTarget)(EEComplexUnit *) const = &IsHelicopterTarget::operator();
#endif
