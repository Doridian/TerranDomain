#include "EEAIAStarPathfindingGoalBase.h"

#include "EEAIContinentManager.h"
#include "EEAIPathGoalModifiers.h"
#include "EEComplexUnit.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

#include <set>

EEAIAStarPathfindingGoalBase::EEAIAStarPathfindingGoalBase()
{
    mUnit = NULL;
    mModifier = NULL;
    FUN_0041d60c();
}

EEAIAStarPathfindingGoalBase::~EEAIAStarPathfindingGoalBase()
{
    FUN_0041d67e(NULL);
    FUN_0041d5dd();
}

void EEAIAStarPathfindingGoalBase::FUN_0041d5ba()
{
    if (mUnit->mClass->mTerrain & kUnitOnWater)
        FUN_0063305a(mUnit, mUnitTiles, 0.0f);
}

void EEAIAStarPathfindingGoalBase::FUN_0041d5dd()
{
    if (mModifier != NULL)
        mModifier->Dereference();
    mModifier = NULL;
}

bool EEAIAStarPathfindingGoalBase::FUN_0041d3e5()
{
    if (mUnit != NULL)
        FUN_0041d5ba();
    FUN_0041d412();
    return true;
}

void EEAIAStarPathfindingGoalBase::FUN_0041d60c()
{
    FUN_0041d67e(NULL);
    mUnknown64 = 0;
    mNearGoal.Clear();
    mUnknown24.Clear();
    mBlocked.clear();
    mUnitTiles.clear();
    mUnknown54.SetXY(0, 0);
    mOffset.SetXY(0.5f, 0.5f);
    mArea = 0;
    mUnknown72 = false;
    mAvoidsShips = false;
}

void EEAIAStarPathfindingGoalBase::FUN_0041d662(EEAIPathGoalModifierBase *modifier)
{
    FUN_0041d5dd();
    mModifier = modifier;
    modifier->Reference();
    mModifier->mGoal = this;
}

void EEAIAStarPathfindingGoalBase::FUN_0041d67e(EEComplexUnit *unit)
{
    if (unit != mUnit) {
        if (mUnit != NULL)
            mUnit->FUN_004fcad3();
        mUnit = unit;
        if (unit != NULL) {
            unit->Reference();
            mOffset.SetXY(0.5f, 0.5f);
            mArea = DAT_00917bc8.FUN_0041e111(mUnit);
            if (mUnit->GetPlayer()->mComputerPlayer != NULL && !mUnit->mClass->FUN_00404b37())
                mAvoidsShips = false;
            else
                mAvoidsShips = true;
        }
    }
}

void EEAIAStarPathfindingGoalBase::FUN_0041d6e6(const U2DPoint<S32> &goal, S32 distance)
{
    mNearGoal.SetTopLeft(goal);
    mNearGoal.SetBottomRight(goal);
    mNearGoal.FUN_0041da0d(distance, true);
}

void EEAIAStarPathfindingGoalBase::FUN_0041d710(const U2DPoint<S32> &start, S32 distance)
{
    mNearStart.SetTopLeft(start);
    mNearStart.SetBottomRight(start);
    mNearStart.FUN_0041da0d(distance, true);
}

void EEAIAStarPathfindingGoalBase::FUN_0041d73a(const U2DPoint<S32> &goal)
{
    if (mUnit != NULL) {
        mBlocked = mUnit->mUnknown194;
        if (mUnit->mClass->mTerrain & kUnitOnWater) {
            Class_0041d812 finder(mUnit, mBlocked, goal, mUnit->mClass->GetIsBelow(), mUnknown72);
            for (UList<EEComplexUnit *>::Node *node = mUnit->mUnknownc4.GetFirst(); node != NULL; node = node->mNext)
                finder.FUN_0041d8a7(node->mData);
            mBlocked.insert(mBlocked.end(), finder.mTiles.begin(), finder.mTiles.end());
        }
    }
}

Class_0041d812::Class_0041d812(EEComplexUnit *unit, const std::vector<U2DPoint<S32> > &known, const U2DPoint<S32> &goal,
                               bool isSubmerged, bool unknown31)
    : mGoal(goal), mUnit(unit), mIsSubmerged(isSubmerged), mUnknown31(unknown31)
{
    for (S32 i = known.size() - 1; i >= 0; i--)
        mKnown.insert(known[i]);
}

bool Class_0041d812::FUN_0041d8a7(EEComplexUnit *unit)
{
    bool result;
    if (unit->mVelocity == 0.0f && (unit->mClass->mTerrain & kUnitOnWater) != 0 && mUnit != unit
        && mIsSubmerged == unit->mClass->GetIsBelow()
        && (mUnit->mActiveGroup == NULL || mUnit->mActiveGroup != unit->mActiveGroup || unit->mClass->mIndex == 0x7e
            || unit->mClass->mIndex == 0x7f))
        result = FUN_0041d920(unit);
    else
        result = false;
    return result;
}

bool Class_0041d812::FUN_0041d920(EEComplexUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;

    // a smaller one that isn't in the way for long makes room by itself
    float size = unit->mClass->mInnerCollisionSphere;
    float ownSize = mUnit->mClass->mInnerCollisionSphere;
    if (size >= ownSize
        || unit->mUnknown320 > gPhysicsThread->mTime) {
        FUN_0063305a(unit, tiles, !mUnknown31 ? 1.0f : 2.0f);
        for (S32 i = tiles.size() - 1; i >= 0; i--) {
            if (!mGoal.IsAt(tiles[i]) && mKnown.find(tiles.begin()[i]) == mKnown.end())
                mTiles.push_back(tiles[i]);
        }
    }
    return false;
}
