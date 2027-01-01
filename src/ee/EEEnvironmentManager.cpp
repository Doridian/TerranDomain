// EEEnvironmentManager: the weather: its storms (EEEMStorm) and how fast the
// clouds go. The class is in EEWorld.h.
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "EEEMStorm.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"

// (our names) tiles a millisecond
const float kLargestCloudStep = 1.0f / 750000.0f;
const float kSlowestClouds = 1.0f / 800000.0f;
const float kFastestClouds = 1.0f / 700000.0f;

const U32 kEffectRain = 84;                         // (our names)
const U32 kEffectSnow = 172;
#ifdef PORT
const S32 kTerrainCold = 5;                         // EEUnitClass: breath shows there by day, too
#endif
const S32 kTagEnvironment = 12;                     // FSPersistent's

EEEnvironmentManager::EEEnvironmentManager()
    : FSPersistent(kTagEnvironment), mUnknown30(0)
{
    mCloudSpeed = kSlowestClouds;
    mWantedCloudSpeed = kSlowestClouds;
    mCloudStep = kLargestCloudStep;
    mNextTime = 0;
    mIsOn = false;
    mInterval = 5000;
    mMostStorms = 3;
    mUnknown40 = 0.25f;
    mUnknown44 = 0.75f;
}

EEEnvironmentManager::~EEEnvironmentManager()
{
    FUN_00524509();
}

bool EEEnvironmentManager::FUN_005240c9(const U2DPoint<S32> &tile, bool isRain, bool isSnow)
{
    bool isSo = false;

    for (S32 i = mStorms.size() - 1; i >= 0 && !isSo; i--) {
        if (isRain && (mStorms[i]->GetKind() == kStormRain || mStorms[i]->GetKind() == kStormHurricane))
            isSo = mStorms[i]->IsOver(tile);
        if (isSnow && (mStorms[i]->GetKind() == kStormSnow || mStorms[i]->GetKind() == kStormBlizzard))
            isSo = mStorms[i]->IsOver(tile);
    }
    return isSo;
}

FSPersistent *EEEnvironmentManager::CreateDefault() const
{
    return new EEEnvironmentManager;
}

void EEEnvironmentManager::FUN_005241c8(U32 time)
{
    float timeOfDay = EEWorld::DAT_00918300.mTimeOfDay;

    FUN_00524554(timeOfDay, time);
    FUN_00524684(timeOfDay, time);
    if (mUnknown30 == 2)
        mUnknown30 = 0;
    mNextTime = URound(mInterval * EEWorld::DAT_00918300.GetGameSpeed()) + time;
}

S32 EEEnvironmentManager::Load(U32 major, U32 minor, FSFile *file)
{
    U32 count = 0;
    S32 result = file->Read(count);

    if (result == keseOK) {
        mStorms.resize(count);
        for (U32 i = 0; i < count; i++) {
            mStorms[i] = new EEEMStorm(kStormNone, this);
            if (result == keseOK)
                result = mStorms[i]->Slot04(major, minor, file);
        }
    }
    if (result == keseOK)
        result = file->Read(mUnknown30);
    if (result == keseOK)
        result = file->Read(mCloudSpeed);
    if (result == keseOK)
        result = file->Read(mWantedCloudSpeed);
    if (result == keseOK)
        result = file->Read(mCloudStep);
    if (result == keseOK)
        result = file->Read(mNextTime);
    if (result == keseOK)
        result = file->Read(mInterval);
    if (result == keseOK)
        result = mUnknown24.Load(*file);
    if (result == keseOK)
        result = mColor.Load(*file);
    if (result == keseOK)
        result = file->Read(mUnknown50);
    return keseOK;
}

S32 EEEnvironmentManager::RepairPointers(U32 major, U32 minor)
{
    for (S32 i = mStorms.size() - 1; i >= 0; i--)
        if (mStorms[i]->Slot08() != keseOK) {
            delete mStorms[i];
            mStorms.erase(mStorms.begin() + i);
        }
    return keseOK;
}

S32 EEEnvironmentManager::Save(U32 major, U32 minor, FSFile *file)
{
    U32 count = mStorms.size();
    S32 result = file->Write(count);

    if (result == keseOK)
        for (U32 i = 0; i < count; i++)
            if (result == keseOK)
                {
                EEEMStorm *&storm = mStorms[i];
                result = storm->Slot0c(major, minor, file);
                }
    if (result == keseOK)
        result = file->Write(mUnknown30);
    if (result == keseOK)
        result = file->Write(mCloudSpeed);
    if (result == keseOK)
        result = file->Write(mWantedCloudSpeed);
    if (result == keseOK)
        result = file->Write(mCloudStep);
    if (result == keseOK)
        result = file->Write(mNextTime);
    if (result == keseOK)
        result = file->Write(mInterval);
    if (result == keseOK)
        result = mUnknown24.Save(*file);
    if (result == keseOK)
        result = mColor.Save(*file);
    if (result == keseOK)
        result = file->Write(mUnknown50);
    return keseOK;
}

void EEEnvironmentManager::FUN_005244a9(bool isOn)
{
    if (mIsOn != isOn) {
        mIsOn = isOn;
        if (!isOn) {
            FUN_00524509();
            EEGraphicEffect::FUN_00404c83(kEffectRain)->FUN_004d164b();
            EEGraphicEffect::FUN_00404c83(kEffectSnow)->FUN_004d164b();
        } else {
            EEGraphicEffect::FUN_00404c83(kEffectRain)->FUN_004d15a2(false);
            EEGraphicEffect::FUN_00404c83(kEffectSnow)->FUN_004d15a2(false);
        }
    }
}

void EEEnvironmentManager::FUN_00524509()
{
    for (S32 i = mStorms.size() - 1; i >= 0; i--) {
        mStorms[i]->FUN_00523c99();
        delete mStorms[i];
    }
    mStorms.clear();
}

// Where a new storm began, there is only a draw of the random numbers and an
// effect that nothing uses (docs/BUGS.md).
void EEEnvironmentManager::FUN_00524554(float timeOfDay, U32 time)
{
    SPEND(2, mStorms.size());
    for (S32 i = mStorms.size() - 1; i >= 0; i--) {
        mStorms[i]->FUN_00523cf6(time);
        if (mStorms[i]->FUN_00523836()) {
            EEEMStorm *storm = mStorms[i];

            storm->FUN_00523c99();
            mStorms.erase(mStorms.begin() + i);
            delete storm;
        }
    }
#ifdef PORT
    if ((EEWorld::DAT_00918300.mOptions.mDifficultyLevel & kRuleWeather) != 0) {
        // With the original's numbers it would always rain in three places: a new one every 25 s, and a storm that is on its
        // way for 10 to 25 minutes. These are ours: one in two minutes for each that there can be, and for 2 to 5
        if (mStorms.size() >= mMostStorms || gPhysicsThread->FUN_004446a5() > 0.04f)
            return;
        // as much of it is snow as there is ground where breath freezes, and a quarter is heavy
        S32 last = EEWorld::DAT_00918300.GetMap()->GetSize() - 1;
        S32 x = gPhysicsThread->FUN_005531c2(0, last);
        S32 y = gPhysicsThread->FUN_005531c2(0, last);
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
        bool isCold = tile != NULL && tile->mTerrainType == kTerrainCold;
        bool isHeavy = gPhysicsThread->FUN_004446a5() < 0.25f;
        mStorms.push_back(new EEEMStorm(isCold ? (isHeavy ? kStormBlizzard : kStormSnow)
                                               : (isHeavy ? kStormHurricane : kStormRain), this));
        mStorms.back()->SetEndTime(time + gPhysicsThread->FUN_005531c2(120, 300) * 1000);
        return;
    }
#endif
    if (mStorms.size() < mMostStorms && gPhysicsThread->FUN_005531a8(0.0001f, 1.0f) <= 0.2f) {
        gPhysicsThread->mRandom.Generate();
        EEGraphicEffect *volatile effect = EEGraphicEffect::FUN_00404c83(kEffectRain);
    }
}

void EEEnvironmentManager::FUN_00524684(float timeOfDay, U32 time)
{
    if (mCloudSpeed != mWantedCloudSpeed) {
        if (mCloudSpeed < mWantedCloudSpeed) {
            mCloudSpeed = mCloudStep + mCloudSpeed;
            if (mCloudSpeed > mWantedCloudSpeed)
                mCloudSpeed = mWantedCloudSpeed;
        } else {
            mCloudSpeed = mCloudSpeed - mCloudStep;
            if (mCloudSpeed < mWantedCloudSpeed)
                mCloudSpeed = mWantedCloudSpeed;
        }
    } else {
        KEPT speed = gPhysicsThread->FUN_005531a8(kSlowestClouds, kFastestClouds);
        mCloudSpeed = speed;
        if (speed != mWantedCloudSpeed) {
            KEPT step = mWantedCloudSpeed - speed;

            step = (float)((step >= 0.0f ? step : -step) * (1.0 / 15.0));
            mCloudStep = (step > 1e-8f ? step : 1e-8f) < kLargestCloudStep ? (step > 1e-8f ? step : 1e-8f)
                                                                           : kLargestCloudStep;
        }
    }
}
