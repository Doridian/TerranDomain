#include <windows.h>

#include "EEMusicManager.h"

#include "../lle/ErrorSystem.h"
#include "../lle/SEConductor.h"
#include "../lle/SEScore.h"
#include "../lle/TMTimer.h"
#include "../lle/TSScheduler.h"
#include "../lle/TSThread.h"
#include "../lle/UMath.h"
#include "../lle/UString.h"
#include "Class_0052aa81.h"
#include "EEMusicObject.h"
#include "EEPlayer.h"
#include "EETechTree.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSPhysics.h"

#define VERIFY(line, condition) \
    if (!(condition)) \
        ESVerify("C:\\sssi development\\Empire Earth\\Empire Earth\\EEMusicManager.cpp", line, #condition)

static const float kFadeSeconds = 3.0f;         // from silence to all of it (our names)
static const float kFadeStep = 0.1f;            // seconds

static UString DAT_009133c8("MusicManager");    // the thread's name
float EEMusicManager::DAT_009133dc = 1.0f / kFadeSeconds;
U32 EEMusicManager::DAT_009133d8 = (U32)(kFadeStep * 1000.0f);

EEMusicManager::EEMusicManager(SEConductor *conductor, S32 inThreadPriority)
    : mConductor(conductor)
{
    mPiece = NULL;
    mScore = 0;
    mUntilCalm = 0;
    mMood = 0;
    mNextMood = 0;
    mState = kMusicStopped;
    mUntilNext = 600000;
    mRandom.SetSeed(TMGetTime());
    VERIFY(121, TSScheduler::CreateEvent(this->mThreadCreated, false) == keseOK);
    VERIFY(122, TSScheduler::CreateEvent(this->mThreadDone, false) == keseOK);
    VERIFY(123, TSScheduler::CreateEvent(this->mExit, false) == keseOK);
    VERIFY(124, TSScheduler::CreateEvent(this->mPause, false) == keseOK);
    VERIFY(125, TSScheduler::CreateEvent(this->mSetIntensity, false) == keseOK);
    VERIFY(126, TSScheduler::CreateEvent(this->mStart, false) == keseOK);
    VERIFY(127, TSScheduler::CreateEvent(this->mStop, false) == keseOK);
    VERIFY(130, TSScheduler::CreateThread(this->mThread, EEMusicManager::MusicManagerMain, (void*)this) == keseOK);
    VERIFY(131, this->mThread->SetPriority(inThreadPriority) == keseOK);
    mThreadCreated->Wait(INFINITE);
    mThread->SetName(DAT_009133c8);
    mConductor->SetIntensity(mMood, true);
}

EEMusicManager::~EEMusicManager()
{
    mExit->Set();
    mThreadDone->Wait(INFINITE);
    TSScheduler::DestroyEvent(mThreadCreated);
    TSScheduler::DestroyEvent(mThreadDone);
    TSScheduler::DestroyEvent(mExit);
    TSScheduler::DestroyEvent(mPause);
    TSScheduler::DestroyEvent(mSetIntensity);
    TSScheduler::DestroyEvent(mStart);
    TSScheduler::DestroyEvent(mStop);
    TSScheduler::DestroyThread(mThread);
}

U32 EEMusicManager::MusicManagerMain(void *inThisPointer)
{
    EEMusicManager *manager = (EEMusicManager *)inThisPointer;
    U32 last = TMGetTime();
    bool isDone = false;
    HANDLE events[5];

    manager->mThreadCreated->Set();
    events[0] = *manager->mExit;
    events[1] = *manager->mPause;
    events[2] = *manager->mSetIntensity;
    events[3] = *manager->mStart;
    events[4] = *manager->mStop;
    UMSetFloatingPointPrecision(kDoublePrecision);
    do {
        if (UMGetFloatingPointPrecision() != kDoublePrecision)
            UMSetFloatingPointPrecision(kDoublePrecision);
        if (UMGetFloatingPointRoundingMode() != 0)
            UMSetFloatingPointRoundingMode(0);
        DWORD event = WaitForMultipleObjects(5, events, FALSE, manager->mUntilNext);
        U32 now = TMGetTime();
        U32 milliseconds = now - last;
        last = now;
        if (manager->mUntilCalm <= milliseconds)
            manager->mUntilCalm = 0;
        else
            manager->mUntilCalm -= milliseconds;
        switch (event) {
        case WAIT_OBJECT_0:
            manager->FUN_0052746f();
            isDone = true;
            break;
        case WAIT_OBJECT_0 + 1:
            manager->FUN_00527225();
            break;
        case WAIT_OBJECT_0 + 2:
            manager->FUN_0052726c();
            if (manager->mState == kMusicPlaying)
                manager->FUN_005276c5(milliseconds);
            break;
        case WAIT_OBJECT_0 + 3:
            if (manager->mState == kMusicPlaying)
                manager->FUN_005276c5(milliseconds);
            else
                manager->FUN_005272be();
            break;
        case WAIT_OBJECT_0 + 4:
            manager->FUN_0052746f();
            break;
        case WAIT_TIMEOUT:
            if (manager->mState == kMusicPlaying)
                manager->FUN_005274a4();
            break;
        case WAIT_FAILED:
            GetLastError();
            break;
        }
    } while (!isDone);
    manager->mThreadDone->Set();
    return 0;
}

void EEMusicManager::FUN_0052721c()
{
    mPause->Set();
}

void EEMusicManager::FUN_00527225()
{
    if (mState == kMusicPlaying) {
        mState = kMusicPaused;
        mConductor->Stop();
    }
}

void EEMusicManager::FUN_0052723c(U32 mood)
{
    if (mUntilCalm == 0 && mood < mMood)
        mUntilCalm = 5000;
    else if (mood > mMood)
        mUntilCalm = 0;
    mNextMood = mood;
    mSetIntensity->Set();
}

void EEMusicManager::FUN_0052726c()
{
    U32 old = mMood;

    if (mUntilCalm == 0 || mNextMood > old) {
        mMood = mNextMood;
        DAT_00919844->SetIntensity(mMood, false);
        if (mMood != old && mState == kMusicPlaying) {
            // (the same either way: the original compares, too)
            if (mMood > old)
                mConductor->TransitionTo(mScore, kSETransitionGroove, kSETransitionMeasure);
            else
                mConductor->TransitionTo(mScore, kSETransitionGroove, kSETransitionMeasure);
        }
    }
}

void EEMusicManager::FUN_005272b5()
{
    mStart->Set();
}

void EEMusicManager::FUN_005272be()
{
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(EEWorld::DAT_00918300.mOwnPlayer);
    EETechTree *techTree = player != NULL ? player->mTechTree : NULL;
    U32 epoch = techTree != NULL ? techTree->GetCurrentEpoch() : 0;
    bool isHeard = mConductor->GetVolume() < -0.0001f || mConductor->GetVolume() > 0.0001f;

    switch (mState) {
    case kMusicStopped:
        mPiece = EEMusicObject::FUN_004d42fa(epoch);
#ifdef PORT
        // a piece that can't be loaded isn't silence: another
        for (U32 i = 0; mPiece->FUN_004d4435() != keseOK && i < 5; i++)
            mPiece = EEMusicObject::FUN_004d42fa(epoch);
#else
        mPiece->FUN_004d4435();
#endif
        mScore = mPiece->GetScore();
        // and on
    case kMusicPaused: {
        mConductor->SetVolume(0.0f);
        SEScore *score = mConductor->GetScore(mScore);
        if (score != NULL) {
            score->SetRepeatCount(100000);
            mConductor->SetIntensity(mMood, false);
            mConductor->SetReverbStyle(mPiece->GetInGain(), mPiece->GetHighFrequencyRatio(), mPiece->GetMix(), mPiece->GetTime());
            mConductor->Play(mScore);
            if (isHeard)
                FUN_005273fd(mConductor);
            mUntilNext = mRandom.Generate(300000, 420000);
            mState = kMusicPlaying;
        } else {
            FUN_00527466();
        }
        break;
    }
    }
}

void EEMusicManager::FUN_005273fd(SEConductor *conductor)
{
    float volume = 0.0f;

    while (volume < DAT_00918ea8.GetMusicVolume()) {
        conductor->SetVolume(volume);
        volume += DAT_009133dc * kFadeStep;
        Sleep(DAT_009133d8);
    }
    conductor->SetVolume(DAT_00918ea8.GetMusicVolume());
}

void EEMusicManager::FUN_00527466()
{
    mStop->Set();
}

void EEMusicManager::FUN_0052746f()
{
    mState = kMusicStopped;
    mConductor->Stop();
    if (mPiece != NULL) {
        S32 result;
        do {
            result = mPiece->FUN_004d44f9();
            Sleep(1);
        } while (result == kErrorRunning);
        mPiece = NULL;
    }
}

void EEMusicManager::FUN_005274a4()
{
    EEMusicObject *old = mPiece;
    EEPlayer *player = EEWorld::DAT_00918300.GetPlayer(EEWorld::DAT_00918300.mOwnPlayer);
    EETechTree *techTree = player != NULL ? player->mTechTree : NULL;
    U32 epoch = techTree != NULL ? techTree->GetCurrentEpoch() : 0;
    bool isHeard = mConductor->GetVolume() < -0.0001f || mConductor->GetVolume() > 0.0001f;

    if (techTree != NULL) {
        mPiece = EEMusicObject::FUN_004d42fa(epoch);
        if (mPiece == old)
            mPiece = EEMusicObject::FUN_004d42fa(epoch);
        if (mPiece != old) {
#ifdef PORT
            EEMusicObject *first = mPiece;

            if (mPiece->FUN_004d4435() != keseOK) {
                mPiece = EEMusicObject::FUN_004d42fa(epoch);
                if (mPiece == first || mPiece == old || mPiece->FUN_004d4435() != keseOK) {
                    mPiece = old;               // which goes on
                    return;
                }
            }
#else
            mPiece->FUN_004d4435();
#endif
            mScore = mPiece->GetScore();
            if (isHeard)
                FUN_0052765e(mConductor);
            mConductor->Stop();
            if (old != NULL) {
                S32 result;
                do {
                    result = old->FUN_004d44f9();
                    Sleep(1);
                } while (result == kErrorRunning);
            }
            SEScore *score = mConductor->GetScore(mScore);
            if (score == NULL)
                return;
            score->SetRepeatCount(100000);
            mConductor->SetIntensity(mMood, false);
            mConductor->SetReverbStyle(mPiece->GetInGain(), mPiece->GetHighFrequencyRatio(), mPiece->GetMix(), mPiece->GetTime());
            mConductor->Play(mScore);
            if (isHeard)
                FUN_005273fd(mConductor);
            mUntilNext = mRandom.Generate(300000, 420000);
        } else {
            mUntilNext = mRandom.Generate(300000, 420000);
        }
    } else {
        mUntilNext = mRandom.Generate(300000, 420000);
    }
    mState = kMusicPlaying;
}

void EEMusicManager::FUN_0052765e(SEConductor *conductor)
{
    float volume = DAT_00918ea8.GetMusicVolume();

    while (volume > 0.0f) {
        conductor->SetVolume(volume);
        volume -= DAT_009133dc * kFadeStep;
        Sleep(DAT_009133d8);
    }
    conductor->SetVolume(0.0f);
}

void EEMusicManager::FUN_005276c5(U32 milliseconds)
{
    if (mUntilNext > milliseconds)
        mUntilNext = mUntilNext - milliseconds;
    else
        FUN_005274a4();
}
