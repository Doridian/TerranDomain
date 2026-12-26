// "Scenario Manager\EESMCondition.cpp" by the order of .text; the name is the class's.
#include "EESMCondition.h"

#include "../lle/FSFile.h"
#include "EEComputerPlayer.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEScenarioManager.h"
#include "EESMObject.h"
#include "EESMPlaces.h"
#include "EESMTrigger.h"
#include "EETechTree.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// spend the inliner's budget (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

// EESMCondition::mKind (our names)
enum {
    kConditionAlways,
    kConditionObject,
    kConditionQuantity,
    kConditionTech,
    kConditionTrigger,
    kConditionDiplomacy,
    kConditionTime,
    kConditionChat
};

EESMCondition::EESMCondition()
{
    {
        UWideString empty("");
        mName = empty;
    }
    {
        UWideString empty("");
        mUnknown18 = empty;
    }
    mKind = kConditionQuantity;
    mObject = 0;
    mPlayers = 7;
    mQuantity = 2;
    mComparison = 2;
    mValue = 0;
    mOtherPlayers = 8;
    mOtherQuantity = 2;
    mTech = 0;
    mTrigger = 0;
    mIsEnabled = false;
    mIsFired = false;
    mWithOtherPlayers = false;
    mTimeTo = 0;
    mTimeFrom = 0;
    mHour = 0;
    mTestDifficulty = false;
    mTestTime = false;
    mTestHour = false;
    mDifficulty = 1;
    mRelation = 0;
    mID = 0;
}

EESMCondition::~EESMCondition()
{
}

bool EESMCondition::FUN_005aa6e4(U32 value, U32 comparison, U32 other)
{
    bool result = false;

    switch (comparison) {
    case 0:
        result = value < other;
        break;
    case 1:
        result = value <= other;
        break;
    case 2:
        result = value == other;
        break;
    case 3:
        result = value >= other;
        break;
    case 4:
        result = value > other;
        break;
    }
    return result;
}

void EESMCondition::FUN_005aa733(const EESMCondition *other)
{
    mName = other->mName;
    mUnknown18 = other->mUnknown18;
    mChat = other->mChat;
    mKind = other->mKind;
    mObject = other->mObject;
    mPlayers = other->mPlayers;
    mQuantity = other->mQuantity;
    mComparison = other->mComparison;
    mValue = other->mValue;
    mOtherPlayers = other->mOtherPlayers;
    mOtherQuantity = other->mOtherQuantity;
    mTech = other->mTech;
    mTrigger = other->mTrigger;
    mIsEnabled = other->mIsEnabled;
    mIsFired = other->mIsFired;
    mWithOtherPlayers = other->mWithOtherPlayers;
    mTimeTo = other->mTimeTo;
    mTimeFrom = other->mTimeFrom;
    mHour = other->mHour;
    mTestDifficulty = other->mTestDifficulty;
    mTestTime = other->mTestTime;
    mTestHour = other->mTestHour;
    mDifficulty = other->mDifficulty;
    mRelation = other->mRelation;
    mID = other->mID;
}

bool EESMCondition::FUN_005aa80b()
{
    std::vector<U32> players;
    std::vector<U32> others;
    EESMObject *object = EEWorld::DAT_00918300.mScenarioManager->FUN_00579460(mObject);
    EESMTrigger *trigger = EEWorld::DAT_00918300.mScenarioManager->FUN_0057ed54(mTrigger);
    bool result = false;
    unsigned char i, j;
    bool goesOn = true;

    switch (mKind) {
    case kConditionAlways:
        result = true;
        break;
    case kConditionObject:
        if (object != NULL)
            result = object->FUN_005b5cae(false);
        else
            result = false;
        break;
    case kConditionQuantity:
    case kConditionTech:
    case kConditionDiplomacy: {
        bool isAny = EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mPlayers, &players, false) == -1;
        result = false;
        for (i = 0; i < players.size(); i++) {
            bool isMet = false;
            if (isAny && result)
                break;
            if (mKind == kConditionDiplomacy) {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
                if (player != NULL) {
                    bool isAnyOther =
                        EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mOtherPlayers, &others, false) == -1;
                    for (j = 0; j < others.size(); j++) {
                        if (isAnyOther) {
                            isMet = player->GetIsEnemy(others[j]) == mRelation;
                            if (isMet)
                                break;
                        } else {
                            if ((isMet || (i == 0 && j == 0)) && player->GetIsEnemy(others[j]) == mRelation)
                                isMet = true;
                            else
                                isMet = false;
                        }
                    }
                }
            } else if (mKind == kConditionQuantity) {
                U32 value = FUN_005aacc4(players[i], mQuantity);
                if (mWithOtherPlayers == true) {
                    bool isAnyOther =
                        EEWorld::DAT_00918300.mScenarioManager->FUN_005a23f6(mOtherPlayers, &others, false) == -1;
                    isMet = false;
                    for (j = 0; j < others.size(); j++) {
                        U32 other = FUN_005aacc4(others[j], mOtherQuantity);
                        if (isAnyOther) {
                            isMet = FUN_005aa6e4(value, mComparison, other);
                            if (isMet)
                                break;
                        } else {
                            if ((isMet || j == 0) && FUN_005aa6e4(value, mComparison, other))
                                isMet = true;
                            else
                                isMet = false;
                        }
                    }
                } else {
                    isMet = FUN_005aa6e4(value, mComparison, mValue);
                }
            } else if (mKind == kConditionTech) {
                EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(players[i]);
                if (player != NULL) {
                    EETechTree *tree = player->mTechTree;
                    if (mTech < kEpochCount) {
                        isMet = tree->GetCurrentEpoch() >= mTech;
                    } else {
                        EETechTreeNode *node = tree->FUN_004019a1(mTech);
                        if (node != NULL && (node->mData->mMakesObject || node->mIsResearched)) {
                            bool isResearched = node->mIsResearched;
                            node->mIsResearched = false;
                            isMet = node->FUN_005be746();
                            node->mIsResearched = isResearched;
                        }
                    }
                }
            }
            if (isAny) {
                result = isMet;
                if (result)
                    break;
            } else {
                if ((result || i == 0) && isMet)
                    result = true;
                else
                    result = false;
            }
        }
        break;
    }
    case kConditionTrigger:
        result = true;
        if (mIsFired)
            result = trigger->mIsFired;
        if (mIsEnabled)
            result = trigger->mIsEnabled;
        break;
    case kConditionTime:
        if (mTestTime) {
            float seconds = EEWorld::DAT_00918300.mScenarioManager->mElapsed * 0.001f;
            if (mTimeFrom <= seconds && mTimeTo >= seconds)
                result = true;
            else
                result = false;
            goesOn = result;
        }
        if (mTestHour && goesOn) {
            U32 hour = (30 - (S32)(EEWorld::DAT_00918300.mTimeOfDay * -24.0f)) % 24U;
            result = hour >= mHour;
            goesOn = result;
        }
        if (mTestDifficulty && goesOn)
            result = DAT_009193f0 == mDifficulty;
        break;
    case kConditionChat: {
        UWideString wanted(mChat);
        UWideString chat(EEWorld::DAT_00918300.mScenarioManager->mChat);
        wanted.ToLower();
        chat.ToLower();
        result = chat.Find(wanted, 0) != chat.GetLength();
        break;
    }
    }
    SPEND4(players), SPEND4(players), SPEND4(players), SPEND4(players);
    return result;
}

U32 EESMCondition::FUN_005aacc4(U32 number, U32 quantity)
{
    U32 result = 0;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(number);

    if (player != NULL) {
        switch (quantity) {
        case 0:
            result = FUN_005aacc4(number, gPhysicsThread->FUN_005531c2(2, 6));
            break;
        case 1:
            result = player->mResources[kFood] + player->mResources[kWood] + player->mResources[kStone]
                + player->mResources[kGold] + player->mResources[kIron];
            break;
        case 2:
            result = player->mResources[kStone];
            break;
        case 3:
            result = player->mResources[kGold];
            break;
        case 4:
            result = player->mResources[kWood];
            break;
        case 5:
            result = player->mResources[kFood];
            break;
        case 6:
            result = player->mResources[kIron];
            break;
        case 7:
            result = player->FUN_00556e11(false, false);
            break;
        case 8:
            result = player->FUN_00556ebc(false);
            break;
        case 9:
            result = player->mUnitCount;
            break;
        case 10:
            if (player->mComputerPlayer != NULL)
                result = player->mComputerPlayer->mDifficulty;
            break;
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
            result = player->mUnknowna44[quantity - 11];
            break;
        case 21:
            result = player->mUnknownab8[0][2];
            break;
        case 22:
            result = player->mUnknownab8[1][2];
            break;
        case 23:
            result = player->mUnknownab8[0][3];
            break;
        case 24:
            result = player->mUnknownab8[1][3];
            break;
        case 25:
            result = player->mUnknownab8[0][1];
            break;
        case 26:
            result = player->mUnknownab8[1][1];
            break;
        case 27:
            result = player->mUnknownab8[0][0];
            break;
        case 28:
            result = player->mUnknownab8[1][0];
            break;
        case 29:
            result = player->mUnknownab8[0][4];
            break;
        case 30:
            result = player->mUnknownab8[1][4];
            break;
        default:
            result = player->mStatistics.FUN_0055dcd3(quantity - 30);
            break;
        }
    }
    return result;
}

S32 EESMCondition::Load(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    result = mName.Load(*file);
    if (result == keseOK)
        result = mUnknown18.Load(*file);
    if (result == keseOK) {
        result = mChat.Load(*file);
        result = file->Read(mKind);
    }
    if (result == keseOK)
        result = file->Read(mObject);
    if (result == keseOK)
        result = file->Read(mPlayers);
    if (result == keseOK)
        result = file->Read(mQuantity);
    if (result == keseOK)
        result = file->Read(mComparison);
    if (result == keseOK)
        result = file->Read(mValue);
    if (result == keseOK)
        result = file->Read(mOtherPlayers);
    if (result == keseOK)
        result = file->Read(mOtherQuantity);
    if (result == keseOK)
        result = file->Read(mTech);
    if (result == keseOK)
        result = file->Read(mTrigger);
    if (result == keseOK)
        result = file->Read(mIsEnabled);
    if (result == keseOK)
        result = file->Read(mIsFired);
    if (result == keseOK)
        result = file->Read(mWithOtherPlayers);
    if (result == keseOK)
        result = file->Read(mTimeTo);
    if (result == keseOK)
        result = file->Read(mTimeFrom);
    if (result == keseOK)
        result = file->Read(mHour);
    if (result == keseOK)
        result = file->Read(mTestDifficulty);
    if (result == keseOK)
        result = file->Read(mTestTime);
    if (result == keseOK)
        result = file->Read(mTestHour);
    if (result == keseOK)
        result = file->Read(mDifficulty);
    if (result == keseOK) {
        result = file->Read(mRelation);
        if (mRelation >= 2)
            mRelation = 1;
    }
    if (result == keseOK)
        result = file->Read(mID);
    return result;
}

void EESMCondition::FUN_005ab054(U32 object, U32 other)
{
    if (mObject == object)
        mObject = other == -1 ? 0 : other;
    else if (mObject == other)
        mObject = object;
    else if (other == -1 && mObject > object)
        mObject--;
}

void EESMCondition::FUN_005ab08a(U32 trigger, U32 other)
{
    if (mTrigger == trigger)
        mTrigger = other == -1 ? 0 : other;
    else if (mTrigger == other)
        mTrigger = trigger;
    else if (other == -1 && mTrigger > trigger)
        mTrigger--;
}

void EESMCondition::FUN_005ab0c0(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mObject, places);
}

void EESMCondition::FUN_005ab0d2(std::map<U32, U32> &places)
{
    FUN_005a9d1b(mTrigger, places);
}

S32 EESMCondition::Save(U32 major, U32 minor, FSFile *file)
{
    S32 result;

    result = mName.Save(*file);
    if (result == keseOK) {
        result = mUnknown18.Save(*file);
        result = mChat.Save(*file);
        result = file->Write(mKind);
    }
    if (result == keseOK)
        result = file->Write(mObject);
    if (result == keseOK)
        result = file->Write(mPlayers);
    if (result == keseOK)
        result = file->Write(mQuantity);
    if (result == keseOK)
        result = file->Write(mComparison);
    if (result == keseOK)
        result = file->Write(mValue);
    if (result == keseOK)
        result = file->Write(mOtherPlayers);
    if (result == keseOK)
        result = file->Write(mOtherQuantity);
    if (result == keseOK)
        result = file->Write(mTech);
    if (result == keseOK)
        result = file->Write(mTrigger);
    if (result == keseOK)
        result = file->Write(mIsEnabled);
    if (result == keseOK)
        result = file->Write(mIsFired);
    if (result == keseOK)
        result = file->Write(mWithOtherPlayers);
    if (result == keseOK)
        result = file->Write(mTimeTo);
    if (result == keseOK)
        result = file->Write(mTimeFrom);
    if (result == keseOK)
        result = file->Write(mHour);
    if (result == keseOK)
        result = file->Write(mTestDifficulty);
    if (result == keseOK)
        result = file->Write(mTestTime);
    if (result == keseOK)
        result = file->Write(mTestHour);
    if (result == keseOK)
        result = file->Write(mDifficulty);
    if (result == keseOK)
        result = file->Write(mRelation);
    if (result == keseOK)
        result = file->Write(mID);
    return result;
}
