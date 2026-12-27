// SESoundManager: the game's sounds. Loads them, hands out the mixer's channels
// by category and priority, and keeps looping sounds that don't get one waiting
// (lle's exports).
#ifndef LLE_SESOUNDMANAGER_H
#define LLE_SESOUNDMANAGER_H

#include "../common/StaticAssert.h"
#include "FSPath.h"
#include "SEMixer.h"
#include "SESMInstanceNode.h"
#include "TSScheduler.h"
#include "UMemoryPool.h"
#include "URandom.h"
#include "UString.h"

#include <map>
#include <vector>

class SESample;

// The IDs are samples' (from Load) and instances' (from Play); -1 is none.
// Most functions take an instance, or its ID.
class LLE_API SESoundManager {
public:
    // 0 channels are as many as the mixer has
    SESoundManager(FSPath *path, SEMixer *mixer, U32 categoryCount, U32 maxChannels);
    ~SESoundManager();

    static void CleanupMemoryPoolAndDestroyCriticalSections();
    static void DumpMemoryPoolInfo();           // nothing in a release
    static void InitializeSoundsPool(U32 itemsPerChunk, U32 maximumChunks, U32 chunks);

    U32 GetAvailableChannels() const { return mChannelCount; }
    TSCriticalSection *GetCriticalSection() const { return mLock; }
    U32 GetHighestTimerDelay() const { return mMixer->GetHighestTimerDelay(); }
    U32 GetInstanceID(SESMInstanceNode *instance);
    bool GetIsLooping(U32 instanceID);
    bool GetIsLooping(SESMInstanceNode *instance);
    bool GetIsMuted() { return mIsMuted; }
    bool GetIsPlaying(U32 instanceID);
    bool GetIsPlaying(SESMInstanceNode *instance);
    float GetMasterVolume() const { return mMixer->GetVolume(); }
    U32 GetMaxChannels() const { return mMixer->GetMaximumChannelCount(); }
    float GetPan(U32 instanceID);
    float GetPan(SESMInstanceNode *instance);
    FSPath *GetPath() const { return mPath; }
    float GetPitch(U32 instanceID);
    float GetPitch(SESMInstanceNode *instance);
    U32 GetSampleID(U32 instanceID);
    U32 GetSampleID(SESMInstanceNode *instance);
    U32 GetSampleRate(U32 instanceID);
    SESMInstanceNode *GetAndReferenceSoundInstance(U32 instanceID);
    S32 GetTimeLeftInMilli(U32 instanceID);
    S32 GetTotalPlayTimeInMilli(U32 sampleID);
    float GetVolume(U32 instanceID);

    // The same file once is the same sample, and has to be unloaded as often
    U32 Load(const UString &name, U32 category, U32 maxInstances);
    S32 MixAhead() { return mMixer->MixAhead(); }
    // the last argument is for nothing
    U32 Play(U32 sampleID, float volume, float pan, float pitch, bool isLooping, char *name);
    SESMInstanceNode *PlayAndReturnReferencedNode(U32 sampleID, float volume, float pan, float pitch, bool isLooping,
                                                  char *name);
    // It's unloaded once it has been played
    S32 RegisterOneShotSound(U32 sampleID, U32 instanceID);
    // How many of the channels a category may have. Returns how many these are
    U32 SetCategoryPercentage(U32 category, float percentage);
    S32 SetCategoryPriority(U32 category, U32 priority);    // 0 is the most important
    void SetIsMuted(bool isMuted) { mIsMuted = isMuted; }
    S32 SetLatency(U32 milliseconds) { return mMixer->SetLatency(milliseconds); }
    S32 SetMasterVolume(float volume);
    S32 SetMaxChannels(U32 count);
    S32 SetPan(U32 instanceID, float pan);
    S32 SetPan(SESMInstanceNode *instance, float pan);
    void SetPath(FSPath *path);
    S32 SetPitch(U32 instanceID, float pitch);
    S32 SetPitch(SESMInstanceNode *instance, float pitch);
    S32 SetSoundParameters(U32 instanceID, float volume, float pan, float pitch);
    S32 SetSoundParameters(SESMInstanceNode *instance, float volume, float pan, float pitch);
    S32 SetVolume(U32 instanceID, float volume);
    S32 SetVolume(SESMInstanceNode *instance, float volume);
    // At once, or at its end
    S32 Stop(U32 instanceID, bool atEnd);
    S32 Stop(SESMInstanceNode *instance, bool atEnd);
    S32 StopAllOneShotSounds();
    S32 Unload(U32 sampleID);

protected:
    static S32 CreateSoundPoolLock();
    static void DestroySoundInstance(SESMInstanceNode *instance);
    static SESMInstanceNode *GetNewSoundInstance();
    U32 GetCategoryPriority(U32 category);
    float GetVolume2(U32 instanceID);
    float GetVolume2(SESMInstanceNode *instance);

    static TSCriticalSection *sSoundNodePoolLock;

private:
    friend class SESMInstanceNode;
    friend class SESMPriorityOrder;

public:         // for the library's instances (*Instances.cpp)
    // the structures' names are ours
    struct OneShotSound {
        SESample *mSample;
        U32 mSampleID;
        U32 mInstanceID;
    };
    struct SampleEntry {
        UString mName;
        std::vector<SESMInstanceNode *> *mInstances;    // 0 once it's unloaded
        U32 mLoadCount;
    };

private:
    struct Category {
        float mPercentage;
        U32 mMaxInstances;
        U32 mInstanceCount;
        U32 mPriority;
    };

    void AddInstanceToPausedQueue(SESMInstanceNode *instance);
    U32 AddNewSampleToPausedQueue(U32 sampleID, float volume, float pan, float pitch, SESMInstanceNode *&instance);
    void AddPrioritizedNodeToPausedQueue(SESMInstanceNode *instance);
    // These free channels, and return one or -1
    void DumpChannel(U32 channel);
    U32 DumpLowerPrioritySample(U32 sampleID, bool isLooping);
    U32 DumpNonPlayingChannels();
    U32 ReplaceCategoryInstance(U32 sampleID);
    U32 ReplaceNonLoopingInstance(U32 sampleID);

    U32 GetCategory(U32 sampleID);
    U32 GetFreeChannel();
    U32 GetMaxCategoryInstances(U32 sampleID);
    U32 GetMaxInstances(U32 sampleID);
    U32 GetNumberOfCategoryInstances(U32 sampleID);
    U32 GetNumberOfInstances(U32 sampleID);
    // where they are, too
    SESMInstanceNode *GetPlayingInstance(U32 instanceID, U32 *index);
    SESMInstanceNode *GetPausedInstance(U32 instanceID, U32 *index);
    U32 GetRandomOffset(SESample *sample);
    S32 GetTimeLeftInMilli(SESMInstanceNode *instance);
    S32 GetTotalPlayTimeInMilli(SESMInstanceNode *instance);
    U32 ReallyPlayIt(U32 channel, U32 sampleID, float volume, float pan, float pitch, bool isLooping,
                     SESMInstanceNode *&instance);
    // The thread that finds channels for the queue
    static U32 Scavenger(void *inThisObject);
    // without the lock
    S32 SetPan2(U32 instanceID, float pan);
    S32 SetPan2(SESMInstanceNode *instance, float pan);
    S32 SetPitch2(U32 instanceID, float pitch);
    S32 SetPitch2(SESMInstanceNode *instance, float pitch);
    S32 SetVolume2(U32 instanceID, float volume);
    S32 SetVolume2(SESMInstanceNode *instance, float volume);
    void UpdateOneShotSounds();

    URandom mRandom;
    std::vector<OneShotSound> mOneShotSounds;
    std::vector<SESMInstanceNode *> mChannels;          // what each plays, or 0
    std::vector<SESMInstanceNode *> mPausedInstances;   // by priority, the most important last
    std::vector<SampleEntry> mSamples;
    std::vector<Category *> mCategories;
    std::map<U32, SESMInstanceNode *> mPausedInstanceMap;
    FSPath *mPath;
    SEMixer *mMixer;
    TSThread *mScavengerThread;
    TSEvent *mScavengerThreadFinishedEvent;
    TSEvent *mScavengerThreadExitEvent;
    TSCriticalSection *mLock;
    U32 mCategoryCount;
    U32 mChannelCount;
    U32 mSampleCount;
    U32 mNextInstanceID;
    bool mIsMuted;

    static UMemoryPool<SESMInstanceNode> sSoundsPool;
};

ASSERT_SIZE(SESoundManager, 0x98);

#endif
