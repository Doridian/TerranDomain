// The sounds of the landscape: what is started, how loud and where, and what each sound's volume is to become.
// The sound engine only notes what it's told.
#include "Replace.h"

#include <string.h>

#define private public
#include "../../src/ee/EEAmbientSoundManager.h"
#include "../../src/ee/EEMap.h"
#include "../../src/ee/EESoundObject.h"
#include "../../src/ee/EEWorld.h"
#undef private

const S32 kSounds = 23;

static Test *sRun;

static U32 __fastcall NotePlay(void *, int, U32 sample, float volume, float pan, float pitch, U32 isLooping, char *name)
{
    sRun->Put(sample);
    sRun->Put(volume);
    sRun->Put(pan);
    sRun->Put(pitch);
    sRun->Put((bool)isLooping);
    sRun->Put(name == NULL);
    return 7;
}

// The manager with a table of sounds, each with a number of its own, and a map of which only how much is in sight counts
class AmbientSide {
public:
    AmbientSide(Test &t) : mTest(t)
    {
        static U32 sManager[sizeof(EEAmbientSoundManager) / 4];
        static U32 sSounds[kSounds][sizeof(EEAmbientSound) / 4];
        static U32 sObjects[kSounds][sizeof(EESoundObject) / 4];
        static U32 sMap[sizeof(EEMap) / 4];

        sRun = &t;
        memset(sManager, 0xcd, sizeof(sManager));
        mManager = (EEAmbientSoundManager *)sManager;
        mSounds = (EEAmbientSound *)sSounds;
        mMap = (EEMap *)sMap;
        EEWorld::DAT_00918300.mMap = mMap;
        Replace((U32)GetProcAddress(GetModuleHandle("Low-Level Engine.dll"), "?Play@SESoundManager@@QAEKKMMM_NPAD@Z"), NotePlay);
        void (EEAmbientSoundManager::*construct)();
        t.Find("EEAmbientSoundManager::EEAmbientSoundManager", construct);
        (mManager->*construct)();
        U32 *vector = (U32 *)&mManager->mSounds;
        vector[1] = (U32)mSounds;
        vector[2] = vector[3] = (U32)(mSounds + kSounds);
        for (S32 i = 0; i < kSounds; i++) {
            mSounds[i].mSoundObject = (EESoundObject *)sObjects[i];
            mSounds[i].mSoundObject->mSound = 100 + i;
        }
    }

    void Fill()
    {
        static const float kPhases[4] = { 0.03f, 0.3f, 0.48f, 0.97f };
        Test &t = mTest;

        for (S32 i = 0; i < kSounds; i++) {
            EEAmbientSound &sound = mSounds[i];
            sound.mInstance = (SESMInstanceNode *)(t.OneIn(3) ? 0 : 0x1234);    // only looked at
            sound.mChance = t.OneIn(3) ? 1.0f : t.OneIn(4) ? 0.0f : t.RandomFloat(0.0f, 1.0f);
            sound.mTarget = t.OneIn(3) ? 0.0f : t.RandomFloat(0.0f, 1.0f);
            sound.mMaximum = t.OneIn(12) ? -0.25f : t.RandomFloat(0.02f, 1.0f);
            sound.mStart = t.RandomFloat(0.0f, 0.5f);
            sound.mInterval = t.Random(0, 40) * 1000;
            sound.mNextTime = t.Random(-20000, 60000);
        }
        EEAmbientWorldAnalyzer &analyzer = mManager->mAnalyzer;
        analyzer.mRaiders = t.OneIn(2) ? 0 : t.Random(1, 4);
        analyzer.mTrees = t.OneIn(4) ? t.Random(155, 165) : t.Random(0, 60);
        analyzer.mCitizens = t.Random(0, 8);
        analyzer.mAttackers = t.Random(0, 9);
        analyzer.mFarms = t.Random(0, 1);
        analyzer.mGoats = t.Random(0, 1);
        analyzer.mEagles = t.Random(0, 1);
        analyzer.mTreeKind = t.Random(0, 3);
        mMap->mTerrainMesh.mVisibleTileCount = t.OneIn(8) ? 0 : t.Random(1, 400);
        mMap->mTerrainMesh.mVisibleWaterTilePercentage = t.OneIn(6) ? 0.7f : t.OneIn(6) ? 0.2f : t.RandomFloat(0.0f, 1.0f);
        mManager->mRandom.SetSeed(t.Random());
        mManager->mPhase = t.Random(0, 4);
        mTime = t.OneIn(4) ? kPhases[t.Random(0, 3)] : t.RandomFloat(-0.1f, 1.1f);
        mNow = t.Random(0, 40000);
    }

    void Put()
    {
        for (S32 i = 0; i < kSounds; i++) {
            mTest.Put(mSounds[i].mTarget);
            mTest.Put(mSounds[i].mNextTime);
        }
        mTest.Put(mManager->mPhase);
        mTest.Put(mManager->mRandom.GetSeed());
    }

    Test &mTest;
    EEAmbientSoundManager *mManager;
    EEAmbientSound *mSounds;
    EEMap *mMap;
    float mTime;
    S32 mNow;
};

DIFFTEST(AmbientManager, "EEAmbientSoundManager::EEAmbientSoundManager")
{
    void (EEAmbientSoundManager::*construct)();
    t.Function(construct);
    while (t.Case(4)) {
        static U32 room[sizeof(EEAmbientSoundManager) / 4];
        memset(room, 0xcd, sizeof(room));
        EEAmbientSoundManager *manager = (EEAmbientSoundManager *)room;
        (manager->*construct)();
        t.Put(&manager->mAnalyzer.mRaiders, 10 * sizeof(S32));      // the kind of the trees isn't set
        t.Put(&manager->mRandom, sizeof(manager->mRandom));
        t.Put((U32)manager->mSounds.size());
        t.Put(&manager->mPhase, (char *)(&manager->mUnknown65 + 1) - (char *)&manager->mPhase);
    }
}

DIFFTEST(AmbientMorning, "EEAmbientSoundManager::FUN_0051a9fe")
{
    void (EEAmbientSoundManager::*begin)(float, S32);
    t.Function(begin);
    AmbientSide side(t);
    while (t.Case(3000)) {
        side.Fill();
        (side.mManager->*begin)(side.mTime, side.mNow);
        side.Put();
    }
}

DIFFTEST(AmbientEvening, "EEAmbientSoundManager::FUN_0051ac04")
{
    void (EEAmbientSoundManager::*begin)(float, S32);
    t.Function(begin);
    AmbientSide side(t);
    while (t.Case(3000)) {
        side.Fill();
        if (t.OneIn(2))
            side.mTime = t.RandomFloat(0.44f, 0.51f);
        (side.mManager->*begin)(side.mTime, side.mNow);
        side.Put();
    }
}

DIFFTEST(AmbientInSight, "EEAmbientSoundManager::FUN_0051b856")
{
    void (EEAmbientSoundManager::*choose)(float, S32);
    t.Function(choose);
    AmbientSide side(t);
    while (t.Case(6000)) {
        side.Fill();
        (side.mManager->*choose)(side.mTime, side.mNow);
        side.Put();
    }
}
