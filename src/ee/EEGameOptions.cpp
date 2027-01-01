#include "EEGameOptions.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/TSLocks.h"
#include "../lle/TSScheduler.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EEGameVariant.h"
#include "EEStartingResources.h"
#include "EEUIManager.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "RandomMapFiles.h"

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Empire Earth\\EEGameOptions.cpp", line, #condition)

#ifndef PORT
const S32 kEpochCount = 14;
#endif

static EEPlayerOptions DAT_00913390;    // the defaults

EEPlayerOptions::EEPlayerOptions()
{
    mType = kPlayerTypeOpen;
    mField_4 = kPlayerTypeOpen;
    mName = "";
    mPing = 0.0f;
    mPlayer = 0;
    mColor = 0;
    mTeam = 0;
    mCivilization = 0;
    mField_34 = false;
    mIsReady = false;
    mField_30 = 0;
    mField_36 = true;
}

EEPlayerOptions &EEPlayerOptions::operator=(const EEPlayerOptions &other)
{
    mType = other.mType;
    mName = other.mName;
    mColor = other.mColor;
    mTeam = other.mTeam;
    mCivilization = other.mCivilization;
    mPing = other.mPing;
    mField_34 = other.mField_34;
    mIsReady = other.mIsReady;
    mPlayer = other.mPlayer;
    mField_36 = other.mField_36;
    mField_4 = other.mField_4;
    mField_30 = other.mField_30;
    return *this;
}

S32 EEPlayerOptions::FUN_00524830(U32 major, U32 minor, FSFile &file)
{
    S32 result = file.Read(mType);
    if (result == keseOK)
        result = mName.Load(file);
    if (result == keseOK)
        result = file.Read(mPing);
    if (result == keseOK)
        result = file.Read(mPlayer);
    if (result == keseOK)
        result = file.Read(mColor);
    if (result == keseOK)
        result = file.Read(mTeam);
    if (result == keseOK)
        result = file.Read(mCivilization);
    if (result == keseOK)
        result = file.Read(mField_34);
    if (result == keseOK)
        result = file.Read(mIsReady);
    if (result == keseOK)
        result = file.Read(mField_36);
    mField_4 = mType;
    return result;
}

void EEPlayerOptions::FUN_005248d4()
{
}

S32 EEPlayerOptions::FUN_005248d5(FSFile &file) const
{
    S32 result = file.Write(mType);
    if (result == keseOK)
        result = mName.Save(file);
    if (result == keseOK)
        result = file.Write(mPing);
    if (result == keseOK)
        result = file.Write(mPlayer);
    if (result == keseOK)
        result = file.Write(mColor);
    if (result == keseOK)
        result = file.Write(mTeam);
    if (result == keseOK)
        result = file.Write(mCivilization);
    if (result == keseOK)
        result = file.Write(mField_34);
    if (result == keseOK)
        result = file.Write(mIsReady);
    if (result == keseOK)
        result = file.Write(mField_36);
    return result;
}

EEGameOptions::EEGameOptions()
{
    VERIFY(302, TSScheduler::CreateReadWriteLock(this->mLock) == keseOK);
    mGameType = 0;
    mStartingResources = 0;
    mGameVariant = 0;
    mStartingEpoch = kEpochCount;
    mEndingEpoch = kEpochCount - 1;
    mMapType = "";
    mField_380 = "";
    mField_394 = "";
    mField_3bc = "";
    mMapSize = 1;
    mGameUnitLimit = 50;
    mWondersForVictory = 3;
    mGameSpeed = 1;
    mDifficultyLevel = 0;
    mField_3fc = 0;
    mVictoryAllowed = true;
    mLockTeams = false;
    mLockSpeed = false;
    mRevealMap = false;
    mCheatCodes = false;
    mRecordGame = false;
    mAllowCustomCivs = false;
    mField_408 = false;
    mField_407 = true;
    for (U32 i = 0; i < kNumPlayerOptions; i++)
        mPlayers[i] = DAT_00913390;
}

EEGameOptions::EEGameOptions(const EEGameOptions &other)
{
    VERIFY(347, TSScheduler::CreateReadWriteLock(this->mLock) == keseOK);
    *this = other;
}

EEGameOptions::~EEGameOptions()
{
    TSScheduler::DestroyReadWriteLock(mLock);
}

EEGameOptions &EEGameOptions::operator=(const EEGameOptions &other)
{
    U32 map;
    if (other.mGameType < 5)
        mGameType = other.mGameType;
    else
        mGameType = 0;
    if (other.mStartingResources < EEStartingResources::FUN_0052577b())
        mStartingResources = other.mStartingResources;
    else
        mStartingResources = 0;
    if (other.mGameVariant < EEGameVariant::FUN_00525763())
        mGameVariant = other.mGameVariant;
    else
        mGameVariant = 0;
    if (other.mStartingEpoch <= kEpochCount)
        mStartingEpoch = other.mStartingEpoch;
    else
        mStartingEpoch = 0;
    if (other.mEndingEpoch < kEpochCount
        && (other.mStartingEpoch == kEpochCount || other.mEndingEpoch >= other.mStartingEpoch))
        mEndingEpoch = other.mEndingEpoch;
    else
        mEndingEpoch = mStartingEpoch;
    if (other.mGameType == 0) {
        if (FUN_0066d65e(other.mMapType, map) == keseOK)
            mMapType = other.mMapType;
        else
            mMapType = FUN_0066d5bc() >= 1 ? FUN_0066d650(0) : UWideString("");
    } else {
        mMapType = other.mMapType;
    }
#ifdef PORT
    if (other.mMapSize < kRandomMapSizes)
#else
    if (other.mMapSize < 6)
#endif
        mMapSize = other.mMapSize;
    else
        mMapSize = 1;
#ifdef PORT
    if ((other.mDifficultyLevel & ~(kComputersPlayFair | kRules)) < 3)
#else
    if (other.mDifficultyLevel < 3)
#endif
        mDifficultyLevel = other.mDifficultyLevel;
    else
        mDifficultyLevel = 0;
    if (other.mGameSpeed < 4)
        mGameSpeed = other.mGameSpeed;
    else
        mGameSpeed = 1;
    if (other.mWondersForVictory <= (U32)DAT_00917bb0.GetField_10(77))
        mWondersForVictory = other.mWondersForVictory;
    else
        mWondersForVictory = 0;
    if (other.mGameUnitLimit <= (U32)DAT_00917bb0.GetField_14(26))
        mGameUnitLimit = other.mGameUnitLimit;
    else
        mGameUnitLimit = DAT_00917bb0.GetField_10(26);
    mField_380 = other.mField_380;
    mField_394 = other.mField_394;
    mField_3fc = other.mField_3fc;
    mVictoryAllowed = other.mVictoryAllowed;
    mLockTeams = other.mLockTeams;
    mLockSpeed = other.mLockSpeed;
    mRevealMap = other.mRevealMap;
    mCheatCodes = other.mCheatCodes;
    mRecordGame = other.mRecordGame;
    mAllowCustomCivs = other.mAllowCustomCivs;
    mField_408 = other.mField_408;
    mField_409 = other.mField_409;
    mField_3bc = other.mField_3bc;
    for (U32 i = 0; i < kNumPlayerOptions; i++)
        mPlayers[i] = other.mPlayers[i];
    return *this;
}

#ifdef PORT
UWideString GetMapSizeName(U32 mapSize)
{
    static const char *const kGreater[kRandomMapSizes - 6] = { "Enormous", "Colossal", "Planetary" };
    UWideString name;

    if (mapSize < 6)
        gResource->GetString(0x7404 + mapSize, name);
    else if (mapSize < kRandomMapSizes)
        name = UWideString(kGreater[mapSize - 6]);
    return name;
}
#endif

void EEGameOptions::FUN_00524e1f(S32 &width, S32 &height) const
{
    switch (mMapSize) {
    case 0:
        width = 42;
        height = 42;
        break;
    case 1:
        width = 58;
        height = 58;
        break;
    case 2:
        width = 75;
        height = 75;
        break;
    case 3:
        width = 105;
        height = 105;
        break;
    case 4:
        width = 160;
        height = 160;
        break;
    case 5:
        width = 220;
        height = 220;
        break;
#ifdef PORT
    case 6:
        width = height = 320;
        break;
    case 7:
        width = height = 440;
        break;
    case 8:
        width = height = 640;
        break;
#endif
    default:
        width = 0;
        height = 0;
        break;
    }
}

bool EEGameOptions::FUN_00524e74(UWideString &name) const
{
    bool isCampaign = false;
    if (mField_380.GetLength() > 0 && mField_3fc > 0 && mField_3bc.GetLength() > 0) {
        name = mField_3bc;
        isCampaign = true;
    } else {
        name = "";
    }
    return isCampaign;
}

void EEGameOptions::FUN_00524ed6()
{
    *this = DAT_00918ea8.mValues;
    mGameType = 0;
    mStartingResources = EEStartingResources::FUN_0052577b() - 1;
    mGameVariant = 0;
    mStartingEpoch = kEpochCount;
    mEndingEpoch = kEpochCount - 1;
    mMapType = FUN_0066d5bc() > 0 ? FUN_0066d650(0) : UWideString("");
    mField_380 = "";
    mField_394 = "";
    mField_3bc = "";
    mMapSize = 1;
    mGameUnitLimit = DAT_00917bb0.GetField_10(27);
    mWondersForVictory = 3;
    mGameSpeed = 1;
    mVictoryAllowed = false;
    mLockTeams = false;
    mLockSpeed = false;
    mRevealMap = false;
    mCheatCodes = true;
    mRecordGame = false;
    mAllowCustomCivs = false;
    mField_408 = false;
    mField_407 = true;
    mField_409 = false;
    mDifficultyLevel = 0;
    if (DAT_00918ea8.mValues.mComputerPlayerDifficultyLevel < 3)
        mDifficultyLevel = DAT_00918ea8.mValues.mComputerPlayerDifficultyLevel;
    for (U32 i = 0; i < kNumPlayerOptions; i++)
        mPlayers[i] = DAT_00913390;
}

S32 EEGameOptions::FUN_0052501a(U32 major, U32 minor, FSFile &file)
{
    UWideString unused;
    S32 result = keseOK;
    U32 i;
    if (major == 0 && minor < 200) {
        for (i = 0; i < kNumPlayerOptions && result == keseOK; i++)
            result = mPlayers[i].FUN_00524830(major, minor, file);
        if (result == keseOK)
            result = file.Read(mGameSpeed);
        if (result == keseOK)
            result = file.Read(mGameType);
        if (result == keseOK)
            result = file.Read(mGameVariant);
        if (result == keseOK)
            result = file.Read(mMapSize);
        if (result == keseOK)
            result = file.Read(mStartingEpoch);
        if (result == keseOK)
            result = file.Read(mEndingEpoch);
        if (result == keseOK) {
            result = file.Read(mStartingResources);
            if (mStartingResources >= EEStartingResources::FUN_0052577b())
                mStartingResources = 0;
        }
        if (result == keseOK)
            result = file.Read(mGameUnitLimit);
        if (result == keseOK)
            result = file.Read(mWondersForVictory);
        if (result == keseOK)
            result = file.Read(mDifficultyLevel);
        if (result == keseOK)
            result = file.Read(mVictoryAllowed);
        if (result == keseOK)
            result = file.Read(mLockTeams);
        if (result == keseOK)
            result = file.Read(mLockSpeed);
        if (result == keseOK)
            result = file.Read(mRevealMap);
        if (result == keseOK)
            result = file.Read(mCheatCodes);
        if (result == keseOK)
            result = file.Read(mRecordGame);
        if (result == keseOK)
            result = file.Read(mAllowCustomCivs);
        if (result == keseOK)
            result = file.Read(mField_408);
        if (result == keseOK)
            result = mField_380.Load(file);
        if (result == keseOK)
            result = mField_394.Load(file);
        if (result == keseOK)
            result = file.Read(mField_3fc);
        if (result == keseOK)
            result = file.Read(mField_409);
    } else {
        for (i = 0; i < kNumPlayerOptions && result == keseOK; i++)
            result = mPlayers[i].FUN_00524830(major, minor, file);
        if (result == keseOK)
            result = file.Read(mGameSpeed);
        if (result == keseOK)
            result = file.Read(mGameType);
        if (result == keseOK)
            result = file.Read(mGameVariant);
        if (result == keseOK)
            result = file.Read(mMapSize);
        if (result == keseOK)
            result = file.Read(mStartingEpoch);
        if (result == keseOK)
            result = file.Read(mEndingEpoch);
        if (result == keseOK) {
            result = file.Read(mStartingResources);
            if (mStartingResources >= EEStartingResources::FUN_0052577b())
                mStartingResources = 0;
        }
        if (result == keseOK)
            result = file.Read(mGameUnitLimit);
        if (result == keseOK)
            result = file.Read(mWondersForVictory);
        if (result == keseOK)
            result = file.Read(mDifficultyLevel);
        if (result == keseOK)
            result = file.Read(mVictoryAllowed);
        if (result == keseOK)
            result = file.Read(mLockTeams);
        if (result == keseOK)
            result = file.Read(mLockSpeed);
        if (result == keseOK)
            result = file.Read(mRevealMap);
        if (result == keseOK)
            result = file.Read(mCheatCodes);
        if (result == keseOK)
            result = file.Read(mRecordGame);
        if (result == keseOK)
            result = file.Read(mAllowCustomCivs);
        if (result == keseOK)
            result = file.Read(mField_408);
        if (result == keseOK)
            result = mField_380.Load(file);
        if (result == keseOK)
            result = mField_394.Load(file);
        if (result == keseOK)
            result = file.Read(mField_3fc);
        if (result == keseOK)
            result = file.Read(mField_409);
        if (result == keseOK)
            result = mField_3bc.Load(file);
    }
    if (mGameVariant >= EEGameVariant::FUN_00525763() || EEGameVariant::Get(mGameVariant) == NULL)
        mGameVariant = 0;
    return result;
}

void EEGameOptions::FUN_00525521()
{
    for (U32 i = 0; i < kNumPlayerOptions; i++)
        mPlayers[i].FUN_005248d4();
}

S32 EEGameOptions::FUN_00525538(FSFile &file) const
{
    S32 result = keseOK;
    for (U32 i = 0; i < kNumPlayerOptions && result == keseOK; i++)
        result = mPlayers[i].FUN_005248d5(file);
    if (result == keseOK)
        result = file.Write(mGameSpeed);
    if (result == keseOK)
        result = file.Write(mGameType);
    if (result == keseOK)
        result = file.Write(mGameVariant);
    if (result == keseOK)
        result = file.Write(mMapSize);
    if (result == keseOK)
        result = file.Write(mStartingEpoch);
    if (result == keseOK)
        result = file.Write(mEndingEpoch);
    if (result == keseOK)
        result = file.Write(mStartingResources);
    if (result == keseOK)
        result = file.Write(mGameUnitLimit);
    if (result == keseOK)
        result = file.Write(mWondersForVictory);
    if (result == keseOK)
        result = file.Write(mDifficultyLevel);
    if (result == keseOK)
        result = file.Write(mVictoryAllowed);
    if (result == keseOK)
        result = file.Write(mLockTeams);
    if (result == keseOK)
        result = file.Write(mLockSpeed);
    if (result == keseOK)
        result = file.Write(mRevealMap);
    if (result == keseOK)
        result = file.Write(mCheatCodes);
    if (result == keseOK)
        result = file.Write(mRecordGame);
    if (result == keseOK)
        result = file.Write(mAllowCustomCivs);
    if (result == keseOK)
        result = file.Write(mField_408);
    if (result == keseOK)
        result = mField_380.Save(file);
    if (result == keseOK)
        result = mField_394.Save(file);
    if (result == keseOK)
        result = file.Write(mField_3fc);
    if (result == keseOK)
        result = file.Write(mField_409);
    if (result == keseOK)
        result = mField_3bc.Save(file);
    return result;
}

bool EEGameOptions::FUN_00524ebb() const
{
    bool result = false;

    if (!gUIManager->mUnknown13c && !mField_409)
        result = true;
    return result;
}
