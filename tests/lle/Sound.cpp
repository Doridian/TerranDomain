// The thread that finds channels for the sounds that wait for one. The mixer
// only writes down what it's told, and sets the samples' fields as Miles' does.
#include "../difftest/Difftest.h"
#include "../difftest/Dinkum.inl"

#include <float.h>
#include <string.h>

#define private public
#define protected public
#include "../../src/lle/SESample.h"
#include "../../src/lle/SESoundManager.h"
#include "../../src/lle/TSLocks.h"

template class std::map<U32, SESMInstanceNode *>;

namespace {

enum { kCategoryCount = 3, kSampleCount = 3, kMostInstances = 3, kMostChannels = 5, kMostWaiting = 6 };
enum { kSoundCount = kSampleCount * kMostInstances + 1 };

template <class T>
struct Memory {                                 // zeros
    Memory() { Clear(); }
    void Clear() { memset(mBytes, 0, sizeof(mBytes)); }
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }

    void *mBytes[(sizeof(T) + sizeof(void *) - 1) / sizeof(void *)];
};

Test *sTest;
Memory<SESoundManager> sManager;
Memory<SEMixer> sMixer;
Memory<SESample> sSounds[kSoundCount];
SESoundManager::Category sCategories[kCategoryCount];
std::vector<SESMInstanceNode *> *sInstances;   // of each sample
SESMInstanceNode *(*sGetNewInstance)();
U32 sRounds;

void PutSound(SESample *sample) { sTest->Put(sample == 0 ? -1 : (S32)(sample - (SESample *)sSounds[0])); }
S32 AnyResult() { return sTest->Random(0, 2); }

S32 IsChannelBusyPlaying(U32 channel)
{
    sTest->Put("IsChannelBusyPlaying");
    sTest->Put(channel);
    sTest->PutOwn((U32)_controlfp(0, 0) & (_MCW_PC | _MCW_RC));
    if (channel == 99)                          // the one that is played once
        return kSEChannelBusy;
    return sTest->OneIn(3) ? kSEChannelFree : sTest->Random(kSEChannelFree - 2, kSEChannelFree - 1);
}
S32 PlayChannel(U32 channel)
{
    sTest->Put("PlayChannel");
    sTest->Put(channel);
    return AnyResult();
}
S32 StopChannel(U32 channel)
{
    sTest->Put("StopChannel");
    sTest->Put(channel);
    return AnyResult();
}
S32 SetChannelSample(U32 channel, SESample *sample)
{
    sTest->Put("SetChannelSample");
    sTest->Put(channel);
    PutSound(sample);
    sample->mMixerChannel = channel;
    return AnyResult();
}
void SetSampleLooping(SESample *sample, bool isLooping)
{
    sTest->Put("SetSampleLooping");
    PutSound(sample);
    sTest->Put(isLooping);
    sample->mIsLooping = isLooping;
}
S32 SetSampleOffset(SESample *sample, U32 offset)
{
    sTest->Put("SetSampleOffset");
    PutSound(sample);
    sTest->Put(offset);
    return AnyResult();
}
S32 SetSamplePan(SESample *sample, float pan)
{
    sTest->Put("SetSamplePan");
    PutSound(sample);
    sTest->Put(sample->mPan = pan);
    return AnyResult();
}
S32 SetSamplePitch(SESample *sample, float pitch)
{
    sTest->Put("SetSamplePitch");
    PutSound(sample);
    sTest->Put(sample->mPitch = pitch);
    return AnyResult();
}
S32 SetSampleVolume(SESample *sample, float volume)
{
    sTest->Put("SetSampleVolume");
    PutSound(sample);
    sTest->Put(sample->mVolume = volume);
    return AnyResult();
}

void PutInstance(SESMInstanceNode *node)
{
    sTest->Put(node != 0);
    if (node == 0)
        return;
    sTest->Put(node->GetReferenceCount());
    sTest->Put(&node->mCategory, BYTES_TO(node, mCategory, mChannel));
    PutSound(node->mSample);
    sTest->Put(node->mVolume);
    sTest->Put(node->mPan);
    sTest->Put(node->mPitch);
    sTest->Put(node->mIsInPool);
}
void PutManager()
{
    SESoundManager *manager = sManager;
    U32 i;
    U32 j;

    for (i = 0; i < manager->mChannels.size(); i++)
        PutInstance(manager->mChannels[i]);
    sTest->Put((U32)manager->mPausedInstances.size());
    for (i = 0; i < manager->mPausedInstances.size(); i++)
        PutInstance(manager->mPausedInstances[i]);
    sTest->Put((U32)manager->mPausedInstanceMap.size());
    for (std::map<U32, SESMInstanceNode *>::iterator each = manager->mPausedInstanceMap.begin();
         each != manager->mPausedInstanceMap.end(); ++each)
        sTest->Put(each->first);
    for (i = 0; i < kSampleCount; i++)
        for (j = 0; j < sInstances[i].size(); j++)
            PutInstance(sInstances[i][j]);
    for (i = 0; i < kSoundCount; i++) {
        sTest->Put(sSounds[i]->mMixerChannel);
        sTest->Put(sSounds[i]->mVolume);
    }
    for (i = 0; i < kCategoryCount; i++)
        sTest->Put(sCategories[i].mInstanceCount);
}

KEPT RandomVolume()
{
    switch (sTest->Random(0, 5)) {
    case 0:
        return 0.0f;
    case 1:
        return 0.01f;                           // as loud as is just heard
    case 2:
        return sTest->RandomFloat(0.0f, 0.02f);
    }
    return sTest->RandomFloat(0.0f, 1.0f);
}

// the case's threads change how the processor computes, which is one more thing the port hasn't
bool sChangesModes;

DWORD Wait(DWORD count, const HANDLE *handles, BOOL all, DWORD milliseconds)
{
    sTest->Put((U32)count);
    sTest->Put(*handles == sManager->mScavengerThreadExitEvent->mHandle);
    sTest->Put((S32)all);
    sTest->Put((U32)milliseconds);
    PutManager();
    // others have changed it meanwhile, and what is heard
    if (sChangesModes && sTest->OneIn(3))
        _controlfp(_PC_24, _MCW_PC);
    if (sChangesModes && sTest->OneIn(3))
        _controlfp(_RC_DOWN, _MCW_RC);
    for (U32 i = 0; i < kSoundCount; i++)
        if (sTest->OneIn(6))
            sSounds[i]->mVolume = RandomVolume();
    if (sTest->OneIn(6))
        sManager->mIsMuted = !sManager->mIsMuted;
    if (sRounds-- == 0)
        return WAIT_OBJECT_0;
    return sTest->OneIn(8) ? WAIT_FAILED : WAIT_TIMEOUT;
}

// in the queue, which has the most important last
void AddWaiting(SESMInstanceNode *node)
{
    node->mChannel = kSEPausedChannel;
    node->Reference();
    node->Reference();
    sManager->mPausedInstances.push_back(node);
    sManager->mPausedInstanceMap[node->mInstanceID] = node;
}

SESMInstanceNode *MakeInstance(U32 sampleID, U32 instanceID)
{
    SESMInstanceNode *node = sGetNewInstance();
    node->mSampleID = sampleID;
    node->mCategory = sampleID % kCategoryCount;
    node->mMaxInstances = sInstances[sampleID].size();
    node->mInstanceID = instanceID;
    node->mVolume = RandomVolume();
    node->mPan = sTest->RandomFloat(-1.0f, 1.0f);
    node->mPitch = sTest->RandomFloat(0.5f, 2.0f);
    return node;
}

void MakeManager()
{
    SESoundManager *manager = sManager;
    U32 nextID = 100;
    U32 channel = 0;
    U32 i;
    U32 j;

    // what was there before is left behind
    sManager.Clear();
    new ((void *)&manager->mRandom) URandom(sTest->Random(1, 30000));
    new ((void *)&manager->mOneShotSounds) std::vector<SESoundManager::OneShotSound>;
    new ((void *)&manager->mChannels) std::vector<SESMInstanceNode *>;
    new ((void *)&manager->mPausedInstances) std::vector<SESMInstanceNode *>;
    new ((void *)&manager->mSamples) std::vector<SESoundManager::SampleEntry>;
    new ((void *)&manager->mCategories) std::vector<SESoundManager::Category *>;
    new ((void *)&manager->mPausedInstanceMap) std::map<U32, SESMInstanceNode *>;
    manager->mMixer = sMixer;
    manager->mCategoryCount = kCategoryCount;
    manager->mSampleCount = kSampleCount;
    manager->mChannelCount = sTest->Random(1, kMostChannels);
    manager->mIsMuted = sTest->OneIn(5);
    for (i = 0; i < kCategoryCount; i++) {
        sCategories[i].mPriority = sTest->Random(0, 2);
        sCategories[i].mInstanceCount = 20;
        manager->mCategories.push_back(&sCategories[i]);
    }
    for (i = 0; i < manager->mChannelCount; i++)
        manager->mChannels.push_back(0);
    for (i = 0; i < kSoundCount; i++) {
        SESample *sound = sSounds[i];
        sound->mMixer = sMixer;
        sound->mVolume = RandomVolume();
        sound->mIsLooping = sTest->OneIn(2);
        sound->mLengthInSamples = sTest->Random(0, 30000);
        sound->mMixerChannel = -1;
    }
    for (i = 0; i < kSampleCount; i++) {
        SESoundManager::SampleEntry entry;
        U32 count = sTest->Random(1, kMostInstances);

        sInstances[i].clear();
        sInstances[i].resize(count, 0);
        for (j = 0; j < count; j++) {
            SESMInstanceNode *node = MakeInstance(i, nextID++);
            sInstances[i][j] = node;
            node->mSample = sSounds[i * kMostInstances + j];
            node->mIndex = j;
            node->mChannel = kSENoChannel;
            if (sTest->OneIn(3)) {
                AddWaiting(node);
            } else if (channel < manager->mChannelCount && !sTest->OneIn(3)) {
                node->mChannel = sTest->OneIn(12) ? (U32)kSEPausedChannel : channel;
                node->mSample->mMixerChannel = channel;
                node->Reference();
                manager->mChannels[channel++] = node;
                if (sTest->OneIn(4))
                    channel++;
            }
        }
        entry.mInstances = sTest->OneIn(6) ? 0 : &sInstances[i];
        entry.mLoadCount = 1;
        manager->mSamples.push_back(entry);
    }
    // and those without a sample
    for (i = sTest->Random(0, kMostWaiting); i > 0; i--) {
        SESMInstanceNode *node = MakeInstance(sTest->Random(0, kSampleCount - 1), nextID++);
        node->mSample = 0;
        node->mIndex = -1;
        AddWaiting(node);
        node->Dereference();
    }
    if (sTest->OneIn(2)) {
        SESoundManager::OneShotSound once = { sSounds[kSoundCount - 1], 0, 0 };
        sSounds[kSoundCount - 1]->mMixerChannel = 99;
        manager->mOneShotSounds.push_back(once);
    }
}

DIFFTEST(Scavenger, "SESoundManager::Scavenger")
{
    U32 (*scavenge)(void *);
    void (*setPoolSize)(U32, U32, U32);
    S32 (*createLock)();
    void (TSCriticalSection::*constructLock)();
    Memory<TSCriticalSection> lock;
    Memory<TSEvent> events[2];
    U32 i;

    sTest = &t;
    t.Function(scavenge);
    t.Find("SESoundManager::InitializeSoundsPool", setPoolSize);
    t.Find("SESoundManager::CreateSoundPoolLock", createLock);
    t.Find("SESoundManager::GetNewSoundInstance", sGetNewInstance);
    t.Find("??0TSCriticalSection@@AAE@XZ", constructLock);
    sInstances = new std::vector<SESMInstanceNode *>[kSampleCount];
    setPoolSize(500, 100, 5);
    createLock();
    (lock->*constructLock)();
    for (i = 0; i < 2; i++) {
        events[i]->mHandle = CreateEvent(0, TRUE, FALSE, 0);
        events[i]->mIsManuallyReset = true;
    }
    sMixer->mIsChannelBusyPlaying = IsChannelBusyPlaying;
    sMixer->mPlayChannel = PlayChannel;
    sMixer->mStopChannel = StopChannel;
    sMixer->mSetChannelSample = SetChannelSample;
    sMixer->mSetSampleLooping = SetSampleLooping;
    sMixer->mSetSampleOffset = SetSampleOffset;
    sMixer->mSetSamplePan = SetSamplePan;
    sMixer->mSetSamplePitch = SetSamplePitch;
    sMixer->mSetSampleVolume = SetSampleVolume;

    while (t.Case(200)) {
        U32 control = _controlfp(0, 0);

        sChangesModes = t.OneIn(2);
        if (sChangesModes && t.IsNotForPort())
            continue;
        MakeManager();
        sManager->mLock = lock;
        sManager->mScavengerThreadExitEvent = events[0];
        sManager->mScavengerThreadFinishedEvent = events[1];
        SetEvent(events[0]->mHandle);
        ResetEvent(events[1]->mHandle);
        sRounds = t.Random(0, 4);
        gSystem.mWait = Wait;
        t.Put(scavenge(sManager));
        gSystem.mWait = 0;
        _controlfp(control, _MCW_PC | _MCW_RC);
        t.Put(lock->mCount);
        for (i = 0; i < 2; i++)
            t.Put((U32)WaitForSingleObject(events[i]->mHandle, 0));
    }
    delete[] sInstances;
}

}
