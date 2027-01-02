#include "EEAmbientSoundManager.h"

#include "../common/Spend.h"
#include "../lle/ESCallerLog.h"
#include "../lle/FSFile.h"
#include "../lle/TMTimer.h"
#include "DbRows.h"
#include "EEAIContinentManager.h"
#include "EEAIForest.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EETechTree.h"
#include "EETown.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "MinMax.h"
#ifdef PORT
#include "../aoc/Paratroopers.h"
#endif

// units by dbobjects.index, and a family (our names)
enum { kUnitGoat = 326, kUnitEagle = 327 };
const S32 kFamilyBomber = 20;

const S32 kSearch = 12000;                          // how long after its time a dog's bark is given up, in ms

// used by none
static ESCallerLog DAT_00913180("UMCos EE-Level", true, 500000);
static ESCallerLog DAT_00913150("UMSin EE-Level", true, 500000);

EEAmbientSound::EEAmbientSound()
    : mSoundObject(NULL), mField_6c(0), mInstance(NULL), mChance(1.0f), mVolume(0.0f), mTarget(0.0f), mMaximum(0.0f),
      mStart(0.0f), mRise(0.0f), mFall(0.0f), mPan(0.0f), mPitch(1.0f), mUnknown38(0.0f), mUnknown3c(1.0f), mInterval(0),
      mNextTime(0)
{
}

EEAmbientSound::~EEAmbientSound()
{
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
}

void EEAmbientSound::FUN_0051a316(DbAmbientSoundRow *row)
{
    mSound = row->sound;
    mSoundObject = NULL;
    mRise = row->field_78;
    mFall = row->field_7c;
    mField_6c = row->sound;
    mStart = row->field_74;
    mMaximum = row->field_70;
    mChance = row->field_80;
    mTarget = 0.0f;
    mVolume = 0.0f;
    mIsLooping = false;
    mNextTime = 0;
    mInterval = row->field_90 != 0 ? row->field_90 * 1000 : 0;
}

void EEAmbientSound::FUN_0051a378()
{
    KEPT volume = mVolume != 0.0f ? mRise * mVolume : mStart;

    if (volume > mTarget)
        volume = mTarget;
    FUN_0051a40b(volume);
}

void EEAmbientSound::FUN_0051a3a8()
{
    KEPT volume = mFall * mVolume;

    if (volume < mTarget)
        volume = mTarget;
    if (volume <= 0.005f)
        volume = 0.0f;
    FUN_0051a40b(volume);
}

bool EEAmbientSound::FUN_0051a3d4()
{
    bool isThere = mSoundObject != NULL;

    if (mSoundObject == NULL) {
        mSoundObject = EESoundObject::FUN_00405a58(mSound);
        if (mSoundObject != NULL) {
            isThere = true;
            mSoundObject->FUN_004d49a6();
            mIsLooping = mSoundObject->IsLooping();
        }
    }
    return isThere;
}

void EEAmbientSound::FUN_0051a40b(float volume)
{
    if (volume > 0.0f) {
        if (mInstance != NULL) {
            mVolume = volume;
            gSoundManager->SetSoundParameters(mInstance, volume, mPan, mPitch);
        } else {
            mVolume = mStart;
            mInstance = gSoundManager->PlayAndReturnReferencedNode(mSoundObject->GetSound(), mStart, mPan, mPitch,
                                                                   mIsLooping, NULL);
        }
    } else {
        if (mInstance != NULL) {
            gSoundManager->Stop(mInstance, true);
            FUN_0051c707();
        }
        mTarget = 0.0f;
        mVolume = 0.0f;
    }
}

void EEAmbientSound::FUN_0051a4b0()
{
    if (mSoundObject != NULL)
        mSoundObject->FUN_004d4aee();
    mSoundObject = NULL;
}

void EEAmbientWorldAnalyzer::FUN_0051a4c5(EEComplexUnit *unit)
{
    U2DPoint<S32> tile;
    EEUnitClass *unitClass = unit->GetClass();

    if (unitClass->mClassType == kClassLandCitizen)
        mCitizens++;
    switch (unitClass->mIndex) {
    case kUnitFarm:
        mFarms++;
        break;
    case kUnitGoat:
        mGoats++;
        break;
    case kUnitEagle:
        mEagles++;
        break;
    }
    if (unit->GetCurrentGoal() != NULL && unit->GetCurrentGoal()->mKind == kGoalAttackUnit
        && (unitClass->mIsInSet71 || unitClass->mIsInSet6e) && unitClass->GetEpoch() >= 1 && unitClass->GetEpoch() <= 8)
        mAttackers++;
#ifdef PORT
    if (unitClass->mFamily == kFamilyBomber && !IsParatrooperPlane(unitClass)) {   // these drop no bombs
#else
    if (unitClass->mFamily == kFamilyBomber) {
#endif
        const EEPlayer *player = EEWorld::DAT_00918300.GetOwnPlayer();

        if (unit->GetPlayer() != player && player->mIsEnemy[unit->GetPlayer()->GetPlayerNumber()] != 0) {
            tile.SetX(unit->GetTileX());
            tile.SetY(unit->GetTileY());
            if (player->GetTechTree()->GetCurrentEpoch() >= 9) {
                for (S32 i = player->mTowns.size() - 1; i >= 0; i--) {
                    EETown *town = player->mTowns[i];
                    if (town->mHull.FUN_0040dda4(tile)) {
                        mRaiders++;
                        break;
                    }
                }
            }
        }
    }
}

void EEAmbientWorldAnalyzer::FUN_0051a5d5(EEUnit *unit)
{
    mTrees++;
    if (mTreeKind == 0) {
        EEAIForest *forest = DAT_00917bc8.FUN_0042c4d5(unit);
        if (forest != NULL)
            mTreeKind = forest->mTreeKind;
    }
}

void EEAmbientWorldAnalyzer::FUN_0051a5fd()
{
    mTrees = 0;
    mCitizens = 0;
    mAttackers = 0;
    mRaiders = 0;
    mFarms = 0;
    mGoats = 0;
    mEagles = 0;
    mUnknown20 = 0;
    mUnknown24 = 0;
    mUnknown28 = 0;
}

EEAmbientSoundManager::EEAmbientSoundManager()
    : mUnknown58(0), mUnknown5c(0), mUnknown60(10), mUnknown64(false), mUnknown65(false)
{
}

EEAmbientSoundManager::~EEAmbientSoundManager()
{
    FUN_0051aef8();
    FUN_0051af34();
}

void EEAmbientSoundManager::FUN_0051a6bf(float time, S32 now)
{
    S32 phase;

    if (time < 0.5f) {
        phase = kPhaseDay;
        if (time >= 0.452f)
            phase = kPhaseEvening;
    } else {
        phase = kPhaseNight;
        if (time >= 0.955f)
            phase = kPhaseMorning;
    }
    mPhase = phase;
    switch (phase) {
    case kPhaseMorning:
        FUN_0051a9fe(time, now);
        break;
    case kPhaseEvening:
        FUN_0051ac04(time, now);
        break;
    case kPhaseDay:
        FUN_0051a7ea(time, now);
        break;
    case kPhaseNight:
        FUN_0051a96d(time, now);
        break;
    }
}

S32 EEAmbientSoundManager::FUN_0051a74e(FSFile &file)
{
    U32 count = 0;
    U32 read = 0;
    DbAmbientSoundRow row;
    S32 result;

    file.Open(1);
    mRandom.SetSeed(TMGetTime());
    result = file.Read(count);
    if (result == 0) {
        mSounds.resize(count);
        for (U32 i = 0; i < count; i++) {
            result = file.Read((unsigned char *)&row, sizeof(row), read);
            if (row.index >= 0)
                mSounds[row.index].FUN_0051a316(&row);
        }
    }
    file.Close();
    return result;
}

void EEAmbientSoundManager::FUN_0051a7ea(float time, S32 now)
{
    mSounds[kAmbientNight].FUN_0051c72b(0.0f);
    if (time <= 0.07f && mSounds[kAmbientRooster].GetNextTime() <= now) {
        time = mRandom.URandom::Generate();
        if (mSounds[kAmbientRooster].GetChance() >= time) {
            float volume;
            float pan;

            if (mAnalyzer.mFarms == 0) {
                volume = FUN_0051a9a3(0.35f, 0.6f);
                pan = FUN_0051a9a3(-1.0f, 1.0f);
            } else {
                volume = 1.0f;
                pan = 0.0f;
            }
            mSounds[kAmbientRooster].Play(mSounds[kAmbientRooster].GetMaximum() * volume,
                                pan, FUN_0051a9a3(0.9f, 1.062f));
            mSounds[kAmbientRooster].SetNextTime(mSounds[kAmbientRooster].GetInterval() + now);
        }
    }
}

void EEAmbientSoundManager::FUN_0051a96d(float time, S32 now)
{
    mSounds[kAmbientNight].FUN_0051c72b(mSounds[kAmbientNight].GetMaximum());
}

KEPT EEAmbientSoundManager::FUN_0051a9a3(float low, float high)
{
    return mRandom.URandom::Generate(low, high);
}

S32 EEAmbientSoundManager::FUN_0051a9bd(S32 low, S32 high)
{
    S32 end = high + 1;
    S32 result = (S32)(mRandom.URandom::Generate() * (end - low) + low);

    if (result == end)
        result = high;
    return result;
}

void EEAmbientSoundManager::FUN_0051a9f0()
{
    FUN_0051aef8();
    mUnknown65 = true;
}

void EEAmbientSoundManager::FUN_0051a9fe(float time, S32 now)
{
    KEPT part = time;

    time = mSounds[kAmbientNight].GetMaximum() * part;
    if (0.0f > time)
        time = 0.0f;
    if (mSounds[kAmbientNight].GetTarget() != time)
        mSounds[kAmbientNight].FUN_0051c72b(time);
    if (mSounds[kAmbientRooster].GetNextTime() <= now) {
        float random = FUN_0051c7bd();

        if (mSounds[kAmbientRooster].GetChance() >= random) {
            float volume;
            float pan;

            if (mAnalyzer.mFarms == 0) {
                volume = FUN_0051a9a3(0.35f, 0.6f);
                pan = FUN_0051a9a3(-1.0f, 1.0f);
            } else {
                volume = 1.0f;
                pan = 0.0f;
            }
            mSounds[kAmbientRooster].Play(mSounds[kAmbientRooster].GetMaximum() * volume,
                                pan, FUN_0051a9a3(0.9f, 1.062f));
            random = mRandom.URandom::Generate();
            mSounds[kAmbientRooster].SetNextTime((S32)(mSounds[kAmbientRooster].GetInterval() * random) + now);
        }
    }
}

void EEAmbientSoundManager::FUN_0051ac04(float time, S32 now)
{
    float part = (time * 2.0f - 0.9f) * 10.0f;
    mSounds[kAmbientNight];                 // the original, too, looks it up and does nothing with it
    float target = EE_MIN(mSounds[kAmbientNight].GetMaximum(),
                          EE_MAX(mSounds[kAmbientNight].GetStart(), mSounds[kAmbientNight].GetMaximum() * part));

    if (mSounds[kAmbientNight].GetTarget() != target)
        mSounds[kAmbientNight].FUN_0051c72b(target);
}

void EEAmbientSoundManager::FUN_0051adc1()
{
    float time = EEWorld::DAT_00918300.GetTimeOfDay();
    S32 now = TMGetTime();

    FUN_0051c7c6(time, now);
    FUN_0051b856(time, now);
    FUN_0051af47(time, now);
    for (S32 i = mSounds.size() - 1; i > 0; i--) {
        if (mSounds[i].GetIsChanging())
            mSounds[i].FUN_0051c77f();
    }
    mAnalyzer.FUN_0051a5fd();
    mAnalyzer.mTreeKind = 0;
    if (mPhase == kPhaseEvening)
        mPhase = 0;
    mUnknown5c = mUnknown60 + mUnknown58;
}

void EEAmbientSoundManager::FUN_0051ae6a(bool isOn)
{
    S32 i;

    if (mUnknown64 != isOn) {
        mUnknown64 = isOn;
        if (!isOn) {
            for (i = mSounds.size() - 1; i > 0; i--) {
                mSounds[i].FUN_0051a40b(0.0f);
                mSounds[i].FUN_0051a4b0();
            }
        } else {
            for (i = mSounds.size() - 1; i > 0; i--)
                mSounds[i].FUN_0051a3d4();
        }
    }
}

void EEAmbientSoundManager::FUN_0051aef8()
{
    for (S32 i = mSounds.size() - 1; i >= 0; i--)
        mSounds[i].FUN_0051c753();
}

void EEAmbientSoundManager::FUN_0051af34()
{
    mSounds.clear();
}

void EEAmbientSoundManager::FUN_0051af3c()
{
    mUnknown65 = false;
    mUnknown58 = mUnknown5c;
}

void EEAmbientSoundManager::FUN_0051af47(float time, S32 now)
{
    U32 tiles = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetNumVisibleTiles();
    float trees = tiles != 0 ? (KEPT)mAnalyzer.mTrees / tiles : 0.0f;      // what part of the ground they cover
    float random;
    float volume;
    float pan;

    if ((mPhase == kPhaseDay || mPhase == kPhaseMorning) && mSounds[kAmbientWind].GetNextTime() <= now) {
        random = FUN_0051c7bd();
#ifdef PORT
        if (mSounds[kAmbientWind].GetChance() > random) {
#else
        if (mSounds[kAmbientWind].GetChance() < random) {
#endif
            mSounds[kAmbientWind].Play(FUN_0051c7bd() * mSounds[kAmbientWind].GetMaximum(),
                                FUN_0051a9a3(-1.0f, 1.0f), FUN_0051a9a3(0.8f, 1.065f));
            mSounds[kAmbientWind].SetNextTime(mSounds[kAmbientWind].GetInterval() + now);
        }
    }
    if ((mPhase == kPhaseNight || mPhase == kPhaseEvening) && mSounds[kAmbientOwl].GetNextTime() <= now) {
        random = FUN_0051c7bd();
#ifdef PORT
        if (mSounds[kAmbientOwl].GetChance() > random) {
#else
        if (mSounds[kAmbientOwl].GetChance() < random) {
#endif
            if (trees >= 0.11f) {
                volume = FUN_0051a9a3(1.0f, 1.3f) * mSounds[kAmbientOwl].GetMaximum();
                pan = 0.0f;
            } else {
                volume = FUN_0051a9a3(0.25f, 0.65f) * mSounds[kAmbientOwl].GetMaximum();
                pan = FUN_0051a9a3(-1.0f, 1.0f);
            }
            mSounds[kAmbientOwl].Play(volume, pan, FUN_0051a9a3(0.9f, 1.065f));
            mSounds[kAmbientOwl].SetNextTime(mSounds[kAmbientOwl].GetInterval() + now);
        }
    }
    if ((mPhase == kPhaseNight || mPhase == kPhaseEvening) && mSounds[kAmbientWolf].GetNextTime() <= now) {
        random = FUN_0051c7bd();
#ifdef PORT
        if (mSounds[kAmbientWolf].GetChance() > random) {
#else
        if (mSounds[kAmbientWolf].GetChance() < random) {
#endif
            pan = FUN_0051a9a3(-1.0f, 1.0f);
            mSounds[kAmbientWolf].Play(mSounds[kAmbientWolf].GetMaximum(), pan,
                                FUN_0051a9a3(0.795f, 1.125f));
            mSounds[kAmbientWolf].SetNextTime(mSounds[kAmbientWolf].GetInterval() + now);
        }
    }
    if (mAnalyzer.mCitizens >= 4 && mSounds[kAmbientDog].GetNextTime() <= now) {
        if (now - mSounds[kAmbientDog].GetNextTime() <= mSounds[kAmbientDog].GetInterval() + kSearch) {
            random = FUN_0051c7bd();
#ifdef PORT
            if (mSounds[kAmbientDog].GetChance() > random) {
#else
            if (mSounds[kAmbientDog].GetChance() < random) {
#endif
                pan = FUN_0051a9a3(-1.0f, 1.0f);
                mSounds[kAmbientDog].Play(mSounds[kAmbientDog].GetMaximum(), pan,
                                    FUN_0051a9a3(0.6f, 1.2f));
                mSounds[kAmbientDog].SetNextTime(mSounds[kAmbientDog].GetInterval() + now);
            }
        } else {
            SPEND(2, mSounds.size());
            mSounds[kAmbientDog].SetNextTime(FUN_0051a9bd(100, mSounds[kAmbientDog].GetInterval()) + now);
        }
    }
}

bool EEAmbientSoundManager::FUN_0051b597(float time, S32 now, bool isSilent, float trees)
{
    bool isSinging = false;

    SPEND(2, mSounds.size());
    if (!isSilent && (mPhase == kPhaseDay || mPhase == kPhaseMorning) && (trees >= 0.11f || mAnalyzer.mTrees >= 160)) {
        EEAmbientSound *forest;
        EEAmbientSound *second;
        EEAmbientSound *third;

        switch (mAnalyzer.mTreeKind) {
        case 2:
            forest = &mSounds[kAmbientJungle];
            second = &mSounds[kAmbientForest];
            third = &mSounds[kAmbientDesert];
            break;
        case 3:
            forest = &mSounds[kAmbientDesert];
            second = &mSounds[kAmbientJungle];
            third = &mSounds[kAmbientForest];
            break;
        default:
            forest = &mSounds[kAmbientForest];
            second = &mSounds[kAmbientJungle];
            third = &mSounds[kAmbientDesert];
            break;
        }

        float target = forest->GetTarget();

        if (target == 0.0f || forest->GetNextTime() < now) {
            forest->SetNextTime(forest->GetInterval() + now);
            target = FUN_0051a9a3(0.05f, forest->GetMaximum() + 0.01f);
        }
        isSinging = true;
        forest->FUN_0051c72b(target);
        if (second->GetInstance() != NULL)
            second->FUN_0051c72b(0.0f);
        if (third->GetInstance() != NULL)
            third->FUN_0051c72b(0.0f);
    } else {
        if (mSounds[kAmbientForest].GetInstance() != NULL)
            mSounds[kAmbientForest].FUN_0051c72b(0.0f);
        if (mSounds[kAmbientJungle].GetInstance() != NULL)
            mSounds[kAmbientJungle].FUN_0051c72b(0.0f);
        if (mSounds[kAmbientDesert].GetInstance() != NULL)
            mSounds[kAmbientDesert].FUN_0051c72b(0.0f);
    }
    return isSinging;
}

void EEAmbientSoundManager::FUN_0051b856(float time, S32 now)
{
    float water = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetVisibileWaterTilePercentage();
    U32 tiles = EEWorld::DAT_00918300.GetMap()->GetTerrainMesh().GetNumVisibleTiles();
    float trees = tiles != 0 ? (KEPT)mAnalyzer.mTrees / tiles : 0.0f;      // what part of the ground they cover
    float random;
    bool isOcean;

    if (mAnalyzer.mCitizens >= 4)
        mSounds[kAmbientTown].FUN_0051c72b(mAnalyzer.mCitizens * 0.02f + mSounds[kAmbientTown].GetStart());
    else if (mSounds[kAmbientTown].GetInstance() != NULL)
        mSounds[kAmbientTown].FUN_0051c72b(0.0f);
    if (mAnalyzer.mAttackers >= 5) {
        mSounds[kAmbientTown].FUN_0051c72b(0.0f);
        mSounds[kAmbientMob].FUN_0051c72b(mAnalyzer.mAttackers * 0.02f + mSounds[kAmbientMob].GetStart());
    } else if (mSounds[kAmbientMob].GetInstance() != NULL)
        mSounds[kAmbientMob].FUN_0051c72b(0.0f);

    if (mAnalyzer.mFarms != 0 && (mPhase == kPhaseDay || mPhase == kPhaseMorning) && mSounds[kAmbientCrow].GetNextTime() <= now) {
        random = FUN_0051c7bd();
        if (mSounds[kAmbientCrow].GetChance() >= random) {
            mSounds[kAmbientCrow].SetNextTime(mSounds[kAmbientCrow].GetInterval() + now);
            mSounds[kAmbientCrow].Play(FUN_0051c7bd() * mSounds[kAmbientCrow].GetMaximum(),
                                FUN_0051a9a3(-1.0f, 1.0f), FUN_0051a9a3(0.865f, 1.066f));
        }
    }
    if (mAnalyzer.mGoats != 0 && (mPhase == kPhaseDay || mPhase == kPhaseMorning) && mSounds[kAmbientGoat].GetNextTime() <= now) {
        random = FUN_0051c7bd();
        if (mSounds[kAmbientGoat].GetChance() >= random) {
            mSounds[kAmbientGoat].SetNextTime(mSounds[kAmbientGoat].GetInterval() + now);
            mSounds[kAmbientGoat].Play(FUN_0051c7bd() * mSounds[kAmbientGoat].GetMaximum(),
                                FUN_0051a9a3(-1.0f, 1.0f), FUN_0051a9a3(0.805f, 1.096f));
        }
    }
    if (mAnalyzer.mEagles != 0 && (mPhase == kPhaseDay || mPhase == kPhaseMorning) && mSounds[kAmbientHawk].GetNextTime() <= now) {
        random = FUN_0051c7bd();
        if (mSounds[kAmbientHawk].GetChance() >= random) {
            mSounds[kAmbientHawk].SetNextTime(mSounds[kAmbientHawk].GetInterval() + now);
            mSounds[kAmbientHawk].Play(FUN_0051c7bd() * mSounds[kAmbientHawk].GetMaximum(),
                                FUN_0051a9a3(-1.0f, 1.0f), FUN_0051a9a3(0.825f, 1.11f));
        }
    }
    if (mAnalyzer.mRaiders == 0) {
        if (mSounds[kAmbientAirRaid].GetTarget() != 0.0f)
            mSounds[kAmbientAirRaid].FUN_0051c72b(0.0f);
    } else {
        mSounds[kAmbientAirRaid].FUN_0051c72b(mSounds[kAmbientAirRaid].GetMaximum());
    }

    isOcean = water > 0.7f || water > 0.2f && trees * 1.5f < water;
    if (isOcean) {
        mSounds[kAmbientOcean].FUN_0051c72b(mSounds[kAmbientOcean].GetMaximum());
    } else if (mSounds[kAmbientOcean].GetInstance() != NULL)
        mSounds[kAmbientOcean].FUN_0051c72b(0.0f);

    mSounds[kAmbientDay].FUN_0051c72b(FUN_0051b597(time, now, false, trees) || isOcean || mPhase == kPhaseNight
                                              || mPhase == kPhaseEvening
                                          ? 0.0f
                                          : mSounds[kAmbientDay].GetMaximum());
}
