#include "EEGameState.h"

#include "EEEffectManager.h"
#include "EEMap.h"
#include "EEPCalamityHelper.h"
#include "EEPlayer.h"
#include "EEScenarioManager.h"
#include "EEWorld.h"

void EEGameState::FUN_00525793()
{
    delete mMap;
    mMap = NULL;
    delete mScenarioManager;
    mScenarioManager = NULL;
    delete mEffects;
    mEffects = NULL;
    delete mCalamities;
    mCalamities = NULL;
    delete mEnvironment;
    mEnvironment = NULL;
    mUnknown4b0.clear();
    for (U32 i = 0; i < mPlayers.size(); i++)
        delete mPlayers[i];
    mPlayers.clear();
    FUN_005258aa();
    FUN_00526a78();
}

void EEGameState::FUN_0052586e()
{
    for (U32 i = 0; i < mUnknown4b0.size(); i++) {
        FSRestorable *&part = mUnknown4b0[i];
        part->RepairPointers(mMajor, mMinor);
    }
}

void EEGameState::FUN_005258aa()
{
    mGameSpeed = 1.0f;
    mZoom = 1.0f;
    mMap = NULL;
    mScenarioManager = NULL;
    mEnvironment = NULL;
    mEffects = NULL;
    mCalamities = NULL;
    mOwnPlayer = 0;
    mSeed = 0;
    mMajor = 0;
    mMinor = 0;
    mTimeOfDay = 0.35f;
    mUnknown4f0 = 3;
    mWaterLevel = 0;
    mUnknown4fb = false;
    mIsLoaded = false;
    mUnknown4fd = false;
    mUnknown4fe = true;
    mUnknown4ff = true;
    mUnknown501 = false;
    mUnknown500 = false;
    mUnknown4f4 = 0;
    mUnknown4f8 = 0;
    mTeams.clear();
    mUnknown490.clear();
    ESChecksum checksum(false);
    mChecksum = checksum;
}

void EEGameState::FUN_00526a78()
{
    mMap = NULL;
    mScenarioManager = NULL;
    mEnvironment = NULL;
    mEffects = NULL;
    mPlayers.clear();
    mCalamities = NULL;
}

void EEGameState::FUN_00526aaa(EEPCalamityHelper *calamities)
{
    if (calamities != mCalamities) {
        if (mCalamities != NULL) {
            mCalamities->FUN_0053d0b9();
            delete mCalamities;
        }
        mCalamities = calamities;
    }
}

void EEGameState::FUN_00526ae1(EEEnvironmentManager *environment)
{
    delete mEnvironment;
    mEnvironment = environment;
}
