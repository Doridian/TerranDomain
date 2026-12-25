#include "EEGoalQueueContainer.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UContainers.h"
#include "../lle/UString.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EEUnitGoal.h"
#include "EmpireEarth.h"
#include "RTSPhysics.h"

const UString EEGoalQueueContainer::sDataStringID("EEGoalQueueContainer-Data");

EEGoalQueueContainer::EEGoalQueueContainer(EEComplexUnit *unit)
{
    mUnit = unit;
    FUN_005f5dcf();
}

EEGoalQueueContainer::EEGoalQueueContainer(const EEGoalQueueContainer &other)
{
    mUnit = other.mUnit;
    FUN_005f5ac9();
    mGoals.resize(other.mGoals.size());
    for (S32 i = other.mGoals.size() - 1; i >= 0; i--) {
        mGoals[i] = other.mGoals[i]->FUN_0060a9cf();
        mGoals[i]->FUN_0060b380(mUnit);
    }
    mUnknown1c = other.mUnknown1c;
    mUnknown20 = other.mUnknown20;
    mUnknown24 = other.mUnknown24;
}

EEGoalQueueContainer::~EEGoalQueueContainer()
{
    FUN_005f5ac9();
}

void EEGoalQueueContainer::FUN_005f5aa2()
{
    if (gPhysicsThread->mTime >= mUnknown20 + mUnknown1c) {
        FUN_005f5ac9();
        FUN_005f5dcf();
    }
}

void EEGoalQueueContainer::FUN_005f5ac9()
{
    for (U32 i = 0; i < mGoals.size(); i++)
        mGoals[i]->Slot68(mUnit);
    UDeleteAll(mGoals);
    FUN_005f5dcf();
}

bool EEGoalQueueContainer::FUN_005f5b1c()
{
    return mUnit->GetPlayer()->mUnknownb49;
}

U32 EEGoalQueueContainer::FUN_005f5b29()
{
    U32 left = 0;
    if (mUnknown24)
        left = mUnknown20 - gPhysicsThread->mTime + mUnknown1c;
    return left;
}

void EEGoalQueueContainer::FUN_005f5b43(U32 time)
{
    if (!mUnknown24) {
        mUnknown24 = true;
        mUnknown1c = gPhysicsThread->mTime;
    }
    mUnknown20 += time;
}

void EEGoalQueueContainer::FUN_005f5b65(U32 index, EEUnitGoal *goal)
{
    if (index < mGoals.size())
        mGoals.insert(mGoals.begin() + index, goal);
    else
        mGoals.push_back(goal);
    goal->FUN_0060b380(mUnit);
}

S32 EEGoalQueueContainer::FUN_005f5bad(U32 major, U32 minor, FSFile &file)
{
    unsigned char kind = 0;
    U32 count;
    EEUnitGoal *goal;

    FUN_005f5ac9();
    S32 result = file.Read(count);
    if (result == keseOK && count > 0) {
        for (U32 i = 0; i < count && result == keseOK; i++) {
            result = file.Read(kind);
            if (result == keseOK) {
                goal = EEUnitGoal::FUN_0062841c(kind);
                result = goal->FUN_006285c3(major, minor, file);
                if (result == keseOK) {
                    mGoals.push_back(goal);
                } else {
                    delete goal;
                    goal = NULL;
                }
            }
        }
    }
    if (result == keseOK)
        result = file.Read(mUnknown1c);
    if (result == keseOK)
        result = file.Read(mUnknown20);
    if (result == keseOK)
        result = file.Read(mUnknown24);
    return result;
}

void EEGoalQueueContainer::FUN_005f5c82()
{
    mGoals.back()->Slot68(mUnit);
    delete mGoals.back();
    mGoals.pop_back();
}

void EEGoalQueueContainer::FUN_005f5cbb()
{
    mGoals.front()->Slot68(mUnit);
    delete mGoals.front();
    mGoals.pop_front();
}

S32 EEGoalQueueContainer::FUN_005f5d0c(U32 major, U32 minor, FSFile &file)
{
    U32 i = mGoals.size();
    S32 result = file.Write(i);
    if (result == keseOK) {
        for (i = 0; i < mGoals.size() && result == keseOK; i++) {
            EEUnitGoal *goal = mGoals[i];
            unsigned char kind = goal->mKind;
            result = file.Write(kind);
            if (result == keseOK)
                result = goal->FUN_006286af(major, minor, file);
        }
    }
    if (result == keseOK)
        result = file.Write(mUnknown1c);
    if (result == keseOK)
        result = file.Write(mUnknown20);
    if (result == keseOK)
        result = file.Write(mUnknown24);
    return result;
}

void EEGoalQueueContainer::FUN_005f5dcf()
{
    mUnknown1c = 0;
    mUnknown20 = 0;
    mUnknown24 = false;
}

EEGoalQueueContainer &EEGoalQueueContainer::operator=(const EEGoalQueueContainer &other)
{
    if (&other != this) {
        mUnit = other.mUnit;
        FUN_005f5ac9();
        mGoals.resize(other.mGoals.size());
        for (S32 i = other.mGoals.size() - 1; i >= 0; i--) {
            mGoals[i] = other.mGoals[i]->FUN_0060a9cf();
            mGoals[i]->FUN_0060b380(mUnit);
        }
        mUnknown1c = other.mUnknown1c;
        mUnknown20 = other.mUnknown20;
        mUnknown24 = other.mUnknown24;
    }
    return *this;
}
