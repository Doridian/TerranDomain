// "Scenario Manager\EESMTrigger.cpp" by the order of .text; the name is the class's.
#include "EESMTrigger.h"

#include "../lle/FSFile.h"
#include "EEPhysics.h"
#include "EEScenarioManager.h"
#include "EESMCondition.h"
#include "EESMPlaces.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// spend the inliner's budget (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND16(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)

// how one goes with the next: mConnective (our names)
enum {
    kConnectiveNone,
    kConnectiveAnd,
    kConnectiveOr
};

EESMTrigger::EESMTrigger()
{
    {
        UWideString empty("");
        mName = empty;
    }
    {
        UWideString empty("");
        mUnknown18 = empty;
    }
    mIsEnabled = true;
    mIsFired = false;
    mUnknown5b = false;
    mRepeats = false;
    mHoldSeconds = 0;
    mTrueSince = 0;
    EESMTConditionWrapper *condition = new EESMTConditionWrapper;
    mConditions.push_back(condition);
    FUN_005b9b98(0, false, 0);
    FUN_005b9bbe(0, kConnectiveNone);
    EESMTEffectWrapper *effect = new EESMTEffectWrapper;
    mEffects.push_back(effect);
    FUN_005b9c96(0, 0, 0);
    FUN_005b9cbc(0, kConnectiveNone);
    mID = 0;
}

EESMTrigger::~EESMTrigger()
{
    while (mConditions.size() > 0) {
        EESMTConditionWrapper *condition = mConditions.back();
        if (condition != NULL)
            delete condition;
        mConditions.pop_back();
    }
    while (mEffects.size() > 0) {
        EESMTEffectWrapper *effect = mEffects.back();
        if (effect != NULL)
            delete effect;
        mEffects.pop_back();
    }
}

void EESMTrigger::FUN_005b9261(const EESMTrigger *other)
{
    mName = other->mName;
    mUnknown18 = other->mUnknown18;
    FUN_005b9c2c(other->mConditions);
    FUN_005b9d2a(other->mEffects);
    mIsEnabled = other->mIsEnabled;
    mIsFired = other->mIsFired;
    mRepeats = other->mRepeats;
    mHoldSeconds = other->mHoldSeconds;
    mID = other->mID;
    mUnknown5b = other->mUnknown5b;
}

void EESMTrigger::FUN_005b92c2(U32 place)
{
    delete mConditions[place];
    mConditions.erase(mConditions.begin() + place);
    if (place == mConditions.size())
        mConditions[place - 1]->mConnective = kConnectiveNone;
}

void EESMTrigger::FUN_005b9339(U32 place)
{
    delete mEffects[place];
    mEffects.erase(mEffects.begin() + place);
    if (place == mEffects.size())
        mEffects[place - 1]->mConnective = kConnectiveNone;
}

void EESMTrigger::FUN_005b93b0(float time)
{
    S32 count;
    S32 i;
    S32 chosen = 0;
    S32 group = 0;
    bool isMet = false;
    bool goesOn = true;

    if (!mIsEnabled)
        return;
    if (EEWorld::DAT_00918300.mUnknownba0 && !mUnknown5b)
        return;

    count = mConditions.size();
    for (i = 0; i < count && goesOn == true; i++) {
        isMet = FUN_005b9609(i)->FUN_005b95aa(goesOn);
        if (!goesOn && FUN_005b9609(i)->mConnective == kConnectiveAnd) {
            // goes on behind the next "or"
            for (S32 j = i + 1; j < count; j++) {
                if (FUN_005b9609(j)->mConnective == kConnectiveOr) {
                    i = j;
                    j = count;
                    goesOn = true;
                }
            }
        }
    }

    if (isMet == true) {
        if (mHoldSeconds != 0) {
            if (mTrueSince != 0) {
                if ((time - mTrueSince) * 0.001f >= mHoldSeconds) {
                    // long enough
                } else {
                    return;
                }
            } else {
                mTrueSince = (U32)time;
                return;
            }
        }
        mIsFired = true;
        mTrueSince = 0;
        if (!mRepeats)
            mIsEnabled = false;

        count = mEffects.size();
        for (i = 0; i < count; i++) {
            if (mEffects[i]->mConnective == kConnectiveOr)
                group++;
        }
        if (group > 0)
            chosen = gPhysicsThread->FUN_005531c2(0, group);
        group = 0;
        for (i = 0; i < count; i++) {
            EESMTEffectWrapper *effect = mEffects[i];
            if (group == chosen) {
                U32 due = (U32)(effect->mDelay * 1000.0f + time);
                EEWorld::DAT_00918300.mScenarioManager->FUN_00573183(effect->mEffect);
                EEWorld::DAT_00918300.mScenarioManager->FUN_0059fe52(effect->mEffect, due, mUnknown5b);
            }
            if (effect->mConnective == kConnectiveOr)
                group++;
            if (group > chosen)
                return;
        }
        return;
    }
    mTrueSince = 0;
    SPEND16(mEffects);
}

bool EESMTConditionWrapper::FUN_005b95aa(bool &goesOn)
{
    EESMCondition *condition = EEWorld::DAT_00918300.mScenarioManager->FUN_0056d186(mCondition);
    bool isMet = condition != NULL && condition->FUN_005aa80b();

    if (mIsNegated == true)
        isMet = !isMet;
    switch (mConnective) {
    case kConnectiveNone:
        goesOn = false;
        break;
    case kConnectiveAnd:
        goesOn = isMet;
        break;
    case kConnectiveOr:
        goesOn = !isMet;
        break;
    }
    return isMet;
}

EESMTConditionWrapper *EESMTrigger::FUN_005b9609(U32 place)
{
    EESMTConditionWrapper *condition = NULL;
    if (place < mConditions.size())
        condition = mConditions[place];
    return condition;
}

EESMTEffectWrapper *EESMTrigger::FUN_005b962d(U32 place)
{
    EESMTEffectWrapper *effect = NULL;
    if (place < mEffects.size())
        effect = mEffects[place];
    return effect;
}

S32 EESMTrigger::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;
    U32 count = 0;
    bool isNegated = false;
    U32 connective = 0;
    U32 place = 0;
    U32 delay = 0;

    result = mName.Load(*file);
    if (result == keseOK)
        result = mUnknown18.Load(*file);
    if (result == keseOK)
        result = file->Read(mIsEnabled);
    if (result == keseOK)
        result = file->Read(mRepeats);
    if (result == keseOK)
        result = file->Read(mIsFired);
    if (result == keseOK)
        result = file->Read(mUnknown5b);
    if (result == keseOK)
        result = file->Read(mHoldSeconds);
    if (result == keseOK)
        result = file->Read(mTrueSince);
    if (result == keseOK)
        result = file->Read(mID);
    if (result == keseOK)
        result = file->Read(count);
    if (result == keseOK) {
        for (U32 i = 0; i < count; i++) {
            result = file->Read(isNegated);
            if (result == keseOK)
                result = file->Read(connective);
            if (result == keseOK)
                result = file->Read(place);
            if (place == -1)
                place = 0;
            if (result != keseOK)
                goto done;
            FUN_005b9b98(i, isNegated, place);
            FUN_005b9bbe(i, connective);
        }
        result = file->Read(count);
        if (result == keseOK) {
            for (U32 j = 0; j < count; j++) {
                result = file->Read(delay);
                if (result == keseOK)
                    result = file->Read(connective);
                if (result == keseOK)
                    result = file->Read(place);
                if (place == -1)
                    place = 0;
                if (result != keseOK)
                    goto done;
                FUN_005b9c96(j, delay, place);
                FUN_005b9cbc(j, connective);
            }
        }
    }
done:
    return result;
}

void EESMTConditionWrapper::FUN_005b9838(U32 condition, U32 other)
{
    if (mCondition == condition)
        mCondition = other == -1 ? 0 : other;
    else if (mCondition == other)
        mCondition = condition;
    else if (other == -1 && mCondition > condition)
        mCondition--;
}

void EESMTConditionWrapper::FUN_005b986e(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mCondition, places);
}

void EESMTEffectWrapper::FUN_005b9880(U32 effect, U32 other)
{
    if (mEffect == effect)
        mEffect = other == -1 ? 0 : other;
    else if (mEffect == other)
        mEffect = effect;
    else if (other == -1 && mEffect > effect)
        mEffect--;
}

void EESMTEffectWrapper::FUN_005b98b6(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mEffect, places);
}

void EESMTrigger::FUN_005b98c8(U32 condition, U32 other)
{
    S32 count = mConditions.size();

    for (S32 i = 0; i < count; i++)
        mConditions[i]->FUN_005b9838(condition, other);
}

void EESMTrigger::FUN_005b9904(U32 effect, U32 other)
{
    S32 count = mEffects.size();

    for (S32 i = 0; i < count; i++)
        mEffects[i]->FUN_005b9880(effect, other);
}

void EESMTrigger::FUN_005b9940(std::map<U32, U32> &places)
{
    S32 count = mConditions.size();

    for (S32 i = 0; i < count; i++)
        mConditions[i]->FUN_005b986e(places);
}

void EESMTrigger::FUN_005b9977(std::map<U32, U32> &places)
{
    S32 count = mEffects.size();

    for (S32 i = 0; i < count; i++)
        mEffects[i]->FUN_005b98b6(places);
}

S32 EESMTrigger::Save(U32 major, U32 minor, FSFile *file) const
{
    S32 result;
    U32 value;
    U32 connective;
    U32 delay;
    U32 i;

    result = mName.Save(*file);
    if (result == keseOK)
        result = mUnknown18.Save(*file);
    if (result == keseOK)
        result = file->Write(mIsEnabled);
    if (result == keseOK)
        result = file->Write(mRepeats);
    if (result == keseOK)
        result = file->Write(mIsFired);
    if (result == keseOK)
        result = file->Write(mUnknown5b);
    if (result == keseOK)
        result = file->Write(mHoldSeconds);
    if (result == keseOK)
        result = file->Write(mTrueSince);
    if (result == keseOK)
        result = file->Write(mID);

    value = mConditions.size();
    if (result == keseOK)
        result = file->Write(value);
    if (result == keseOK) {
        for (i = 0; i < mConditions.size(); i++) {
            bool isNegated = mConditions[i]->mIsNegated;
            result = file->Write(isNegated);
            connective = mConditions[i]->mConnective;
            if (result == keseOK)
                result = file->Write(connective);
            value = mConditions[i]->mCondition;
            if (result == keseOK)
                result = file->Write(value);
            if (result != keseOK)
                break;
        }
    }

    value = mEffects.size();
    if (result == keseOK)
        result = file->Write(value);
    if (result == keseOK) {
        for (i = 0; i < mEffects.size(); i++) {
            delay = mEffects[i]->mDelay;
            result = file->Write(delay);
            connective = mEffects[i]->mConnective;
            if (result == keseOK)
                result = file->Write(connective);
            value = mEffects[i]->mEffect;
            if (result == keseOK)
                result = file->Write(value);
            if (result != keseOK)
                return result;
        }
    }
    return result;
}

void EESMTrigger::FUN_005b9b98(U32 place, bool isNegated, U32 condition)
{
    mConditions[place]->mIsNegated = isNegated;
    mConditions[place]->mCondition = condition;
}

void EESMTrigger::FUN_005b9bbe(U32 place, U32 connective)
{
    if (place == mConditions.size() - 1 && connective != kConnectiveNone)
        mConditions.push_back(new EESMTConditionWrapper);
    mConditions[place]->mConnective = connective;
}

void EESMTrigger::FUN_005b9c2c(const std::vector<EESMTConditionWrapper *> &conditions)
{
    while (mConditions.size() > 1)
        FUN_005b92c2(1);
    for (U32 i = 0; i < conditions.size(); i++) {
        EESMTConditionWrapper *condition = conditions[i];
        FUN_005b9b98(i, condition->mIsNegated, condition->mCondition);
        FUN_005b9bbe(i, condition->mConnective);
    }
}

void EESMTrigger::FUN_005b9c96(U32 place, U32 delay, U32 effect)
{
    mEffects[place]->mDelay = delay;
    mEffects[place]->mEffect = effect;
}

void EESMTrigger::FUN_005b9cbc(U32 place, U32 connective)
{
    if (place == mEffects.size() - 1 && connective != kConnectiveNone)
        mEffects.push_back(new EESMTEffectWrapper);
    mEffects[place]->mConnective = connective;
}

void EESMTrigger::FUN_005b9d2a(const std::vector<EESMTEffectWrapper *> &effects)
{
    while (mEffects.size() > 1)
        FUN_005b9339(1);
    for (U32 i = 0; i < effects.size(); i++) {
        EESMTEffectWrapper *effect = effects[i];
        FUN_005b9c96(i, effect->mDelay, effect->mEffect);
        FUN_005b9cbc(i, effect->mConnective);
    }
}
