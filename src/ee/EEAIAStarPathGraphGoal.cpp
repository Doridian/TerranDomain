#include "EEAIAStarPathGraphGoal.h"

#include "EEAIAStarGraphMachineBase.h"
#include "EEAIPathSector.h"
#include "EEAIPathSubSector.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"

EEAIAStarPathGraphGoal::EEAIAStarPathGraphGoal()
{
    mUnit = NULL;
    mModifier = NULL;
    FUN_0041e6b0();
}

void EEAIAStarPathGraphGoal::FUN_00464072()
{
    if (mModifier != NULL)
        mModifier->Dereference();
    mModifier = NULL;
}

EEAIAStarPathGraphGoal::~EEAIAStarPathGraphGoal()
{
    FUN_0041e704(NULL);
    FUN_00464072();
}

void EEAIAStarPathGraphGoal::FUN_0041e318(EEAIAStarGraphMachineBase *machine)
{
    bool isThere = false;
    EEAIAStarGraphNode *node = mStorage->GetCurrent();
    if (node == NULL) {
        bool isMore = mStorage->GetOpen() != NULL || mStorage->GetCheapest() != NULL;
        for (S32 i = mStorage->GetHashSize() - 1; i >= 0 && !isMore; i--)
            isMore = mStorage->GetOpenOf(i) != NULL;
        if (!isMore) {
            mIsPartial = true;
            mUnknown35 = mUnknown32;
        }
    } else if (UMAbs(node->mX - mGoal.GetX()) <= 1 && UMAbs(node->mY - mGoal.GetY()) <= 1) {
        mIsPartial = false;
        mUnknown35 = mUnknown32;
        isThere = node->mID == mGoalID;
    }
    if (!mIsPartial)
        mIsPartial = !isThere && machine->GetSteps() >= machine->FUN_004a445c();
}

bool EEAIAStarPathGraphGoal::FUN_0041e3c0(EEAIAStarGraphNode *node)
{
    bool result = node == NULL;
    if (!result) {
        result = node->mSubSector == mGoalSubSector;
        if (!result && UMAbs(node->mSubSector->mSector->mPlace.GetX() - mGoalPlace.GetX()) <= 1
            && UMAbs(node->mSubSector->mSector->mPlace.GetY() - mGoalPlace.GetY()) <= 1
            && node->mSubSector->FUN_0041e7c3(mGoalSubSector))
            result = !mPassable.mIsPassable[mGoalSubSector->mKind];
    }
    return result;
}

void EEAIAStarPathGraphGoal::FUN_0041e421(std::vector<S32> &way)
{
    U2DPoint<S32> place;
    S32 id = 0;
    bool isMore = mStorage->FUN_0041a3a5(place, id);
    if (isMore) {
        way.push_back(id);
        do {
            place.SetXY(0, 0);
            id = 0;
            isMore = mStorage->FUN_0041a49c(place, id);
            if (isMore == true)
                way.push_back(id);
        } while (isMore);
    }
}

void EEAIAStarPathGraphGoal::FUN_0041e48d(std::vector<U2DPoint<S32> > &places, std::vector<S32> &way)
{
    U2DPoint<S32> place;
    S32 id = 0;
    const bool &theIsMore = mStorage->FUN_0041a3a5(place, id);
    bool isMore = theIsMore;
    if (isMore) {
        if (places.empty() || !place.IsAt(places.back()))
            places.push_back(place);
        way.push_back(id);
        do {
            place.SetXY(0, 0);
            id = 0;
            isMore = mStorage->FUN_0041a49c(place, id);
            if (isMore != true)
                continue;
            if (places.empty() || !place.IsAt(places.back()))
                places.push_back(place);
            way.push_back(id);
        } while (isMore);
    }
}

void EEAIAStarPathGraphGoal::FUN_0041e568(EEComplexUnit *unit)
{
    if (unit != NULL)
        unit->mClass->FUN_0061e60c(unit, mPassable);
}

S32 EEAIAStarPathGraphGoal::FUN_0041e584(EEAIAStarGraphNode *from, EEAIPathSubSector *to)
{
    EEAIPathSector *fromSector = from->mSubSector->mSector;
    EEAIPathSector *toSector = to->mSector;
    S32 result;
    if (fromSector != toSector) {
        if (fromSector->mPlace.GetX() != toSector->mPlace.GetX() && fromSector->mPlace.GetY() != toSector->mPlace.GetY())
            result = 14;
        else
            result = 10;
    } else {
        result = 1;
    }
    return result;
}

bool EEAIAStarPathGraphGoal::FUN_0041e5b6(EEAIPathSubSector *subSector, EEAIPathSubSector *from)
{
    bool result = mPassable.mIsPassable[subSector->mKind];
    if (!result && subSector->mKind == 14)
        result = subSector->FUN_0042e9de(mPlayer);
    if (result && from != NULL && subSector->mBetween.size() > 0)
        result = FUN_0041e5fa(subSector, from);
    return result;
}

bool EEAIAStarPathGraphGoal::FUN_0041e5fa(EEAIPathSubSector *subSector, EEAIPathSubSector *from)
{
    std::vector<SubSectorPair> between;
    subSector->FUN_0042e988(from->mID, between);
    bool result = between.size() == 0;
    for (S32 i = between.size() - 1; i >= 0 && !result; i--) {
        if (mPassable.mIsPassable[between[i].first->mKind] == true || mPassable.mIsPassable[between[i].second->mKind] == true)
            result = true;
    }
    return result;
}

bool EEAIAStarPathGraphGoal::FUN_0041e68c()
{
    FUN_0041e568(mUnit);
    mGoalPlace = mGoalSubSector->mSector->mPlace;
    return true;
}

void EEAIAStarPathGraphGoal::FUN_0041e6b0()
{
    FUN_0041e791();
    FUN_0041e704(NULL);
    FUN_00464072();
    mUnknown70 = 0;
    mStartSubSector = NULL;
    mGoalSubSector = NULL;
    mPassable.Clear();
}

void EEAIAStarPathGraphGoal::FUN_0041e6e8(EEAIGraphPathGoalModifierBase *modifier)
{
    FUN_00464072();
    mModifier = modifier;
    modifier->Reference();
    mModifier->mGoal = this;
}

void EEAIAStarPathGraphGoal::FUN_0041e704(EEComplexUnit *unit)
{
    if (unit != mUnit) {
        if (mUnit != NULL)
            mUnit->FUN_004fcad3();
        mUnit = unit;
        if (unit != NULL)
            unit->Reference();
    }
}
