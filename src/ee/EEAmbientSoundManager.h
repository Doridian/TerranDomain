// EEAmbientSoundManager: the sounds of the landscape: the sea, forests, towns, birds and wolves. What the camera
// shows and the time of day choose them. docs/GAMECODE.md, "Sound".
#ifndef EE_EEAMBIENTSOUNDMANAGER_H
#define EE_EEAMBIENTSOUNDMANAGER_H

#include "../common/Spend.h"
#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/SESMInstanceNode.h"
#include "../lle/SESoundManager.h"
#include "../lle/URandom.h"
#include "EESoundObject.h"
#include "EEUnit.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"

#include <vector>

class DbAmbientSoundRow;
class EEComplexUnit;
class FSFile;

// the places in db\dbambientsounds.dat (our names, from the rows' own)
enum {
    kAmbientTown = 1,
    kAmbientMob,
    kAmbientOcean,
    kAmbientNight = 7,
    kAmbientAirRaid,
    kAmbientRooster,
    kAmbientOwl,
    kAmbientCrow,
    kAmbientWind,
    kAmbientDay,
    kAmbientWolf,
    kAmbientHawk,
    kAmbientDog = 18,
    kAmbientGoat,
    kAmbientForest,
    kAmbientJungle,
    kAmbientDesert
};

// the times of day, which mPhase is (our names)
enum {
    kPhaseMorning = 1,              // the last of the night: 0.955 of the day and later
    kPhaseEvening,                  // 0.452 to 0.5
    kPhaseDay,                      // until then
    kPhaseNight                     // from 0.5 on
};

// One of them. Its volume goes towards a target a step at a time
class EEAmbientSound {
public:
    EEAmbientSound();
    virtual ~EEAmbientSound();

    void FUN_0051a316(DbAmbientSoundRow *row);
    void FUN_0051a378();                        // a step louder
    void FUN_0051a3a8();                        // a step quieter
    bool FUN_0051a3d4();                        // loads its sound: whether there's one
    void FUN_0051a40b(float volume);            // plays at a volume, or stops at 0
    void FUN_0051a4b0();                        // lets go of its sound
    void FUN_0051c707()                         // and of what plays
    {
        if (mInstance != NULL)
            mInstance->Dereference();
        mInstance = NULL;
    }
    void FUN_0051c72b(float target)
    {
        if (target <= mMaximum) {
            if (target < 0.0f)
                target = 0.0f;
        } else {
            target = mMaximum;
        }
        mTarget = target;
    }
    void FUN_0051c753()                         // stops it
    {
        if (mInstance != NULL) {
            gSoundManager->Stop(mInstance, true);
            FUN_0051c707();
        }
        mVolume = 0.0f;
        mTarget = 0.0f;
    }
    void FUN_0051c77f()                         // a step towards the target
    {
        if (mVolume != mTarget) {
            if (mVolume < mTarget)
                FUN_0051a378();
            else
                FUN_0051a3a8();
        }
    }

    // (our names)
    void Play(float volume, float pan, float pitch)     // once
    {
        gSoundManager->Play(mSoundObject->mSound, volume, pan, pitch, false, NULL);
    }
    SESMInstanceNode *GetInstance() const { return mInstance; }
    float GetChance() const { return mChance; }
    bool GetIsChanging() const { return mVolume != mTarget; }
    float GetTarget() const { return mTarget; }
    float GetMaximum() const { return mMaximum; }
    float GetStart() const { return mStart; }
    S32 GetInterval() const { return mInterval; }
    S32 GetNextTime() const { return mNextTime; }
    void SetNextTime(S32 time) { mNextTime = time; }

    EESoundObject *mSoundObject;                // 4  referenced

private:
    U32 mField_6c;                              // 8  dbsounds.index
    SESMInstanceNode *mInstance;                // c  what plays, referenced; for those that go on
    U32 mSound;                                 // 10 the same as mField_6c
    float mChance;                              // 14 0 to 1
    float mVolume;                              // 18
    float mTarget;                              // 1c
    float mMaximum;                             // 20
    float mStart;                               // 24 the first step
    float mRise;                                // 28 factors for a step
    float mFall;                                // 2c
    float mPan;                                 // 30
    float mPitch;                               // 34
    float mUnknown38;                           // 38
    float mUnknown3c;                           // 3c
    S32 mInterval;                              // 40 in ms, for those that are played once
    S32 mNextTime;                              // 44
    bool mIsLooping;                            // 48
};

ASSERT_SIZE(EEAmbientSound, 0x4c);

// What the frames show, counted while they are drawn
class EEAmbientWorldAnalyzer {
public:
    EEAmbientWorldAnalyzer() { FUN_0051a5fd(); }
    virtual ~EEAmbientWorldAnalyzer() {}

    void FUN_0051a4c5(EEComplexUnit *unit);
    void FUN_0051a5d5(EEUnit *unit);            // one that's drawn as a tree is
    void FUN_0051a5fd();                        // forgets it all
    void FUN_00506249(EEUnit *unit)
    {
        if (unit->GetClass()->mField_198 == 3)
            FUN_0051a5d5(unit);
    }

    S32 mRaiders;                               // 4  enemies' planes over the player's towns
    S32 mTrees;                                 // 8
    S32 mCitizens;                              // c
    S32 mAttackers;                             // 10 units of the first epochs that attack one
    S32 mFarms;                                 // 14
    S32 mGoats;                                 // 18
    S32 mEagles;                                // 1c
    S32 mUnknown20;                             // 20
    S32 mUnknown24;                             // 24
    S32 mUnknown28;                             // 28
    S32 mTreeKind;                              // 2c the first tree's forest's, EEAIForest::mTreeKind; 0 without
};

ASSERT_SIZE(EEAmbientWorldAnalyzer, 0x30);

class EEAmbientSoundManager {
public:
    EEAmbientSoundManager();
    virtual ~EEAmbientSoundManager();

    void FUN_0051a6bf(float time, S32 now);     // another time of day begins
    S32 FUN_0051a74e(FSFile &file);             // reads the ambient sounds
    void FUN_0051a7ea(float time, S32 now);     // what each time begins with: the day
    void FUN_0051a96d(float time, S32 now);     // the night
    void FUN_0051a9fe(float time, S32 now);     // the morning
    void FUN_0051ac04(float time, S32 now);     // the evening
    float FUN_0051a9a3(float low, float high);
    S32 FUN_0051a9bd(S32 low, S32 high);        // both included
    void FUN_0051a9f0();                        // it stops
    void FUN_0051adc1();                        // plays what fits what was counted
    void FUN_0051ae6a(bool isOn);
    void FUN_0051aef8();                        // stops the sounds
    void FUN_0051af34();                        // and lets go of them
    void FUN_0051af3c();                        // from the start again
    void FUN_0051af47(float time, S32 now);     // wind, owl, wolf, dog
    bool FUN_0051b597(float time, S32 now, bool isSilent, float trees);     // the birds of a forest: whether one sings
    void FUN_0051b856(float time, S32 now);     // what is in sight
    float FUN_0051c7bd() { return mRandom.URandom::Generate(); }
    // whether another time of day has begun
    void FUN_0051c7c6(float time, S32 now)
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
        if (phase != mPhase) {
            SPEND(3, time);  // the compiler does not put it in line, as it is longer
            SPEND(3, now);
            SPEND(3, mPhase);
            FUN_0051a6bf(time, now);
        }
    }
    bool FUN_00506262() const                   // whether it's time to count again
    {
        return mUnknown58 >= mUnknown5c && mUnknown64 == true && !mUnknown65;
    }

    // a frame shows a unit (our names)
    void CountUnit(EEComplexUnit *unit) { mAnalyzer.FUN_0051a4c5(unit); }
    void CountSimpleUnit(EEUnit *unit) { mAnalyzer.FUN_00506249(unit); }

    EEAmbientWorldAnalyzer mAnalyzer;           // 4
    URandomIntegers mRandom;                    // 34
    std::vector<EEAmbientSound> mSounds;        // 44 by dbambientsounds.index
    S32 mPhase;                                 // 54 kPhaseMorning and so on
    S32 mUnknown58;                             // 58 how many frames since it counted
    S32 mUnknown5c;                             // 5c and when it's to count again
    S32 mUnknown60;                             // 60 so many frames later
    bool mUnknown64;                            // 64 it's on
    bool mUnknown65;                            // 65 it's stopped: nothing is counted
};

ASSERT_SIZE(EEAmbientSoundManager, 0x68);

extern EEAmbientSoundManager DAT_009174e0;

#endif
