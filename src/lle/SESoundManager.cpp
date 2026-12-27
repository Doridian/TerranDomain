#ifndef PORT
#include <windows.h>        // renames CreateEvent, as in the original
#endif

#include "SESoundManager.h"

#include "ErrorSystem.h"
#include "SESample.h"
#include "TSThread.h"
#include "UFloat.h"
#include "UMath.h"

#include <algorithm>
#include <float.h>

#define FILE_NAME ES_SOURCE("Sound Engine\\SESoundManager.cpp")

#define SE_INAUDIBLE 0.01f          // our name

UMemoryPool<SESMInstanceNode> SESoundManager::sSoundsPool;
TSCriticalSection *SESoundManager::sSoundNodePoolLock;

SESMInstanceNode::SESMInstanceNode()
{
    Clear();
    SetReferenceCountToZeroWithoutDeleting();
    mIsInPool = true;
}

SESMInstanceNode::~SESMInstanceNode()
{
}

void SESMInstanceNode::Clear()
{
    mCategory = -1;
    mSampleID = -1;
    mMaxInstances = 0;
    mInstanceID = -1;
    mIndex = -1;
    mChannel = -1;
    mSample = 0;
    mVolume = 0.0f;
    mPan = 0.0f;
    mPitch = 0.0f;
    mIsInPool = false;
}

void SESMInstanceNode::LastDereference()
{
    SetReferenceCountToZeroWithoutDeleting();
    DeleteThis();
    SESoundManager::sSoundNodePoolLock->Enter();
    SESoundManager::sSoundsPool.Delete(this);
    SESoundManager::sSoundNodePoolLock->Leave();
}

void SESMInstanceNode::InitializeFromPool()
{
    Clear();
    Reference();
}

SESoundManager::SESoundManager(FSPath *inPath, SEMixer *inMixer, U32 inCategoryCount, U32 inMaxChannels)
{
    ES_VERIFY_AT(FILE_NAME, 198, inMixer != NULL);
    ES_VERIFY_AT(FILE_NAME, 199, inCategoryCount > 0);
    ES_VERIFY_AT(FILE_NAME, 203, SESoundManager::CreateSoundPoolLock() == keseOK);
    mPath = inPath;
    if (mPath != 0)
        mPath->Reference();
    mMixer = inMixer;
    mCategoryCount = inCategoryCount;
    if (inMaxChannels != 0)
        mChannelCount = inMaxChannels;
    else
        mChannelCount = mMixer->GetChannelCount();
    mSampleCount = 0;
    mNextInstanceID = 0;

    U32 i;
    mCategories.resize(inCategoryCount);
    for (i = 0; i < inCategoryCount; i++)
        mCategories[i] = 0;
    mChannels.resize(mChannelCount);
    for (i = 0; i < mChannelCount; i++)
        mChannels[i] = 0;

    S32 theResult = TSScheduler::CreateCriticalSection(mLock);
    ES_VERIFY_AT(FILE_NAME, 239, theResult == keseOK);
    ES_VERIFY_AT(FILE_NAME, 242, TSScheduler::CreateEvent(this->mScavengerThreadFinishedEvent) == keseOK);
    ES_VERIFY_AT(FILE_NAME, 243, TSScheduler::CreateEvent(this->mScavengerThreadExitEvent) == keseOK);
    ES_VERIFY_AT(FILE_NAME, 249, TSScheduler::CreateThread(this->mScavengerThread, SESoundManager::Scavenger, this) == keseOK);
    mScavengerThread->SetName(UString("SoundScavngr"));

    for (i = 0; i < inCategoryCount; i++)
        SetCategoryPercentage(i, 1.0f);
    InitializeSoundsPool(500, 100, 5);
    mIsMuted = false;
}

SESoundManager::~SESoundManager()
{
    U32 i;
    std::map<U32, SESMInstanceNode *>::iterator paused;

    mPausedInstances.size(), mPausedInstances.size();       // for nothing: it decides what else the compiler puts in line
    mScavengerThreadExitEvent->Set();
    mScavengerThreadFinishedEvent->Wait(INFINITE);
    TSScheduler::DestroyThread(mScavengerThread);
    TSScheduler::DestroyEvent(mScavengerThreadFinishedEvent);
    TSScheduler::DestroyEvent(mScavengerThreadExitEvent);
    TSScheduler::DestroyCriticalSection(mLock);

    for (i = 0; i < mPausedInstances.size(); i++) {
        if (mPausedInstances[i] != 0) {
            mPausedInstances[i]->Dereference();
            mPausedInstances[i] = 0;
        }
    }
    for (paused = mPausedInstanceMap.begin(); paused != mPausedInstanceMap.end(); ++paused) {
        if ((*paused).second != 0)
            (*paused).second->Dereference();
    }
    mPausedInstanceMap.clear();

    for (i = 0; i < mSampleCount; i++) {
        std::vector<SESMInstanceNode *> *instances = mSamples[i].mInstances;
        U32 count = GetMaxInstances(i);
        if (instances != 0) {
            for (U32 j = 0; j < count; j++) {
                delete (*instances)[j]->mSample;
                (*instances)[j]->mSample = 0;
                (*instances)[j]->Dereference();
            }
            delete instances;
        }
    }
    for (i = 0; i < mCategoryCount; i++) {
        if (mCategories[i] != 0)
            delete mCategories[i];
    }
    mMixer->StopAllChannels();
    mMixer->DestroyChannels();
    if (mPath != 0)
        mPath->Dereference();
}

void SESoundManager::AddInstanceToPausedQueue(SESMInstanceNode *instance)
{
    mMixer->StopChannel(instance->mSample->GetMixerChannel());
    if (instance->mChannel != kSENoChannel) {
        if (mChannels[instance->mChannel] != 0)
            mChannels[instance->mChannel]->Dereference();
        mChannels[instance->mChannel] = 0;
    }
    instance->mChannel = kSEPausedChannel;
    AddPrioritizedNodeToPausedQueue(instance);
}

U32 SESoundManager::AddNewSampleToPausedQueue(U32 sampleID, float volume, float pan, float pitch,
                                              SESMInstanceNode *&instance)
{
    U32 result = -1;
    instance = 0;
    U32 count = GetMaxInstances(sampleID);
    std::vector<SESMInstanceNode *> *instances = mSamples[sampleID].mInstances;
    if (instances != 0) {
        SESMInstanceNode *node = (*instances)[0];
        for (U32 i = 0; i < count; i++) {
            node = (*instances)[i];
            if (node->mChannel == kSENoChannel) {
                node->mSample->SetIsLooping(true);
                node->mInstanceID = mNextInstanceID++;
                result = node->mInstanceID;
                node->mIndex = i;
                AddInstanceToPausedQueue(node);
                mCategories[node->mCategory]->mInstanceCount++;
                instance = node;
                node->Reference();
                SetVolume2(node, volume);
                SetPan2(node, pan);
                SetPitch2(node, pitch);
                break;
            }
        }
        if (result == -1) {
            SESMInstanceNode *extra = GetNewSoundInstance();
            extra->mCategory = node->mCategory;
            extra->mInstanceID = mNextInstanceID++;
            extra->mSample = 0;
            extra->mPan = pan;
            extra->mPitch = pitch;
            extra->mSampleID = sampleID;
            extra->mChannel = kSEPausedChannel;
            extra->mMaxInstances = node->mMaxInstances;
            extra->mVolume = volume;
            mCategories[extra->mCategory]->mInstanceCount++;
            AddPrioritizedNodeToPausedQueue(extra);
            result = extra->mInstanceID;
            instance = extra;
            extra->Reference();
            extra->Dereference();
        }
    }
    return result;
}

void SESoundManager::AddPrioritizedNodeToPausedQueue(SESMInstanceNode *instance)
{
    U32 count = mPausedInstances.size();
    U32 priority = GetCategoryPriority(instance->mCategory);
    instance->Reference();
    if (count > 0) {
        for (U32 i = 0; i < count; i++) {
            if (GetCategoryPriority(mPausedInstances[i]->mCategory) <= priority) {
                mPausedInstances.insert(mPausedInstances.begin() + i, instance);
                goto isInserted;
            }
        }
    }
    mPausedInstances.push_back(instance);
isInserted:
    instance->Reference();
    mPausedInstanceMap[instance->mInstanceID] = instance;
}

void SESoundManager::DumpMemoryPoolInfo()
{
}

void SESoundManager::CleanupMemoryPoolAndDestroyCriticalSections()
{
    if (sSoundNodePoolLock != 0) {
        sSoundNodePoolLock->Enter();
        sSoundsPool.Clear();
        sSoundNodePoolLock->Leave();
        TSScheduler::DestroyCriticalSection(sSoundNodePoolLock);
        sSoundNodePoolLock = 0;
    }
}

S32 SESoundManager::CreateSoundPoolLock()
{
    return TSScheduler::CreateCriticalSection(sSoundNodePoolLock);
}

void SESoundManager::DestroySoundInstance(SESMInstanceNode *instance)
{
    if (instance != 0)
        instance->Dereference();
}

void SESoundManager::DumpChannel(U32 channel)
{
    if (channel != kSENoChannel && mChannels[channel] != 0) {
        SESMInstanceNode *node = mChannels[channel];
        mMixer->StopChannel(node->mSample->GetMixerChannel());
        mMixer->SetSampleOffset(node->mSample, 0);
        mCategories[node->mCategory]->mInstanceCount--;
        node->mChannel = kSENoChannel;
        mChannels[channel]->Dereference();
        mChannels[channel] = 0;
    }
}

// The best channel of a kind to free (our name). Nobody uses its second field.
struct DumpCandidate {
    U32 mChannel;
    U32 mUnused;
    bool mIsLooping;
    float mSecondsLeft;
};

U32 SESoundManager::DumpLowerPrioritySample(U32 sampleID, bool isLooping)
{
    U32 result = -1;
    U32 priority = mCategories[GetCategory(sampleID)]->mPriority;
    DumpCandidate lower;
    DumpCandidate same;
    lower.mChannel = -1;
    lower.mIsLooping = false;
    lower.mSecondsLeft = FLT_MAX;
    same.mChannel = -1;
    same.mIsLooping = false;
    same.mSecondsLeft = FLT_MAX;

    for (U32 i = 0; i < mChannelCount; i++) {
        SESMInstanceNode *node = mChannels[i];
        if (node != 0) {
            if (mCategories[node->mCategory]->mPriority > priority) {
                if (node->mSample->GetIsLooping()) {
                    if (lower.mChannel == -1) {
                        lower.mChannel = i;
                        lower.mIsLooping = true;
                        lower.mSecondsLeft = FLT_MAX;
                    }
                } else {
                    float seconds = GetTimeLeftInMilli(node) * 0.001f;
                    if (seconds < lower.mSecondsLeft) {
                        lower.mIsLooping = false;
                        lower.mSecondsLeft = seconds;
                        lower.mChannel = i;
                    }
                }
            } else if (mCategories[node->mCategory]->mPriority == priority) {
                if (node->mSample->GetIsLooping()) {
                    if (same.mChannel == -1) {
                        same.mChannel = i;
                        same.mIsLooping = true;
                        same.mSecondsLeft = FLT_MAX;
                    }
                } else {
                    float seconds = GetTimeLeftInMilli(node) * 0.001f;
                    if (seconds < same.mSecondsLeft) {
                        same.mIsLooping = false;
                        same.mSecondsLeft = seconds;
                        same.mChannel = i;
                    }
                }
            }
        }
    }
    if (lower.mChannel != -1) {
        if (lower.mIsLooping == true)
            AddInstanceToPausedQueue(mChannels[lower.mChannel]);
        else
            DumpChannel(lower.mChannel);
        result = lower.mChannel;
    } else if (same.mChannel != -1) {
        if (same.mIsLooping == true) {
            AddInstanceToPausedQueue(mChannels[same.mChannel]);
            result = same.mChannel;
        } else if (!isLooping) {
            std::vector<SESMInstanceNode *> *instances = mSamples[sampleID].mInstances;
            if (instances != 0) {
                if (GetTotalPlayTimeInMilli((*instances)[0]) * 0.001f > same.mSecondsLeft) {
                    DumpChannel(same.mChannel);
                    result = same.mChannel;
                }
            }
        }
    }
    return result;
}

U32 SESoundManager::DumpNonPlayingChannels()
{
    U32 result = -1;
    for (U32 i = 0; i < mChannelCount; i++) {
        SESMInstanceNode *node = mChannels[i];
        if (node != 0 && mMixer->IsChannelBusyPlaying(node->mSample->GetMixerChannel()) == kSEChannelFree
            && !node->mSample->GetIsLooping()) {
            DumpChannel(i);
            result = i;
        }
    }
    return result;
}

U32 SESoundManager::GetCategory(U32 sampleID)
{
    U32 result = -1;
    std::vector<SESMInstanceNode *> *instances = mSamples[sampleID].mInstances;
    if (instances != 0)
        result = (*instances)[0]->mCategory;
    return result;
}

U32 SESoundManager::GetCategoryPriority(U32 category)
{
    U32 result = -1;
    if (mCategories[category] != 0)
        result = mCategories[category]->mPriority;
    return result;
}

U32 SESoundManager::GetFreeChannel()
{
    U32 result = -1;
    for (U32 i = 0; i < mChannelCount; i++) {
        if (mChannels[i] == 0) {
            result = i;
            break;
        }
    }
    return result;
}

U32 SESoundManager::GetInstanceID(SESMInstanceNode *instance)
{
    U32 result = -1;
    if (instance != 0) {
        mLock->Enter();
        result = instance->mInstanceID;
        mLock->Leave();
    }
    return result;
}

bool SESoundManager::GetIsLooping(U32 instanceID)
{
    bool result = false;
    if (instanceID != -1) {
        U32 index;
        mLock->Enter();
        SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
        if (node == 0)
            node = GetPausedInstance(instanceID, 0);
        if (node != 0) {
            if (node->mSample != 0)
                result = node->mSample->GetIsLooping();
            else
                result = true;
        }
        mLock->Leave();
    }
    return result;
}

bool SESoundManager::GetIsLooping(SESMInstanceNode *instance)
{
    bool result = false;
    if (instance != 0) {
        mLock->Enter();
        if (instance->mSample != 0)
            result = instance->mSample->GetIsLooping();
        else
            result = true;
        mLock->Leave();
    }
    return result;
}

bool SESoundManager::GetIsPlaying(U32 instanceID)
{
    U32 index;
    bool result = false;
    mLock->Enter();
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0 && node->mSample != 0) {
        result = node->mSample->GetMixerChannel() != 0 && node->mSample->GetMixerChannel() != kSENoChannel;
    }
    mLock->Leave();
    return result;
}

bool SESoundManager::GetIsPlaying(SESMInstanceNode *instance)
{
    bool result = false;
    if (instance != 0) {
        mLock->Enter();
        if (instance->mSample != 0)
            result = instance->mSample->GetMixerChannel() != 0 && instance->mSample->GetMixerChannel() != kSENoChannel;
        mLock->Leave();
    }
    return result;
}

U32 SESoundManager::GetMaxCategoryInstances(U32 sampleID)
{
    U32 result = 0;
    if (mSamples[sampleID].mInstances != 0) {
        U32 category = GetCategory(sampleID);
        if (category != -1)
            result = mCategories[category]->mMaxInstances;
    }
    return result;
}

U32 SESoundManager::GetMaxInstances(U32 sampleID)
{
    U32 result = 0;
    std::vector<SESMInstanceNode *> *instances = mSamples[sampleID].mInstances;
    if (instances != 0)
        result = instances->size();
    return result;
}

SESMInstanceNode *SESoundManager::GetNewSoundInstance()
{
    sSoundNodePoolLock->Enter();
    SESMInstanceNode *result = sSoundsPool.New();
    result->InitializeFromPool();
    sSoundNodePoolLock->Leave();
    return result;
}

U32 SESoundManager::GetNumberOfCategoryInstances(U32 sampleID)
{
    U32 result = 0;
    if (mSamples[sampleID].mInstances != 0) {
        U32 category = GetCategory(sampleID);
        if (category != -1)
            result = mCategories[category]->mInstanceCount;
    }
    return result;
}

U32 SESoundManager::GetNumberOfInstances(U32 sampleID)
{
    U32 result = 0;
    std::vector<SESMInstanceNode *> *instances = mSamples[sampleID].mInstances;
    if (instances != 0) {
        U32 i;
        for (i = 0; i < instances->size(); i++) {
            if ((*instances)[i]->mChannel != kSENoChannel)
                result++;
        }
        for (i = 0; i < mPausedInstances.size(); i++) {
            if (mPausedInstances[i]->mSampleID == sampleID && mPausedInstances[i]->mSample == 0)
                result++;
        }
    }
    return result;
}

float SESoundManager::GetPan(U32 instanceID)
{
    U32 index;
    float result;
    mLock->Enter();
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0) {
        if (node->mSample != 0)
            result = node->mSample->GetPan();
        else
            result = node->mPan;
    } else
        result = 0.0f;
    mLock->Leave();
    return result;
}

float SESoundManager::GetPan(SESMInstanceNode *instance)
{
    float result = 0.0f;
    if (instance != 0) {
        mLock->Enter();
        if (instance->mSample != 0)
            result = instance->mSample->GetPan();
        else
            result = instance->mPan;
        mLock->Leave();
    }
    return result;
}

float SESoundManager::GetPitch(U32 instanceID)
{
    U32 index;
    float result;
    mLock->Enter();
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0) {
        if (node->mSample != 0)
            result = node->mSample->GetPitch();
        else
            result = node->mPitch;
    } else
        result = 1.0f;
    mLock->Leave();
    return result;
}

float SESoundManager::GetPitch(SESMInstanceNode *instance)
{
    float result = 0.0f;
    if (instance != 0) {
        mLock->Enter();
        if (instance->mSample != 0)
            result = instance->mSample->GetPitch();
        else
            result = instance->mPitch;
        mLock->Leave();
    }
    return result;
}

SESMInstanceNode *SESoundManager::GetPlayingInstance(U32 instanceID, U32 *index)
{
    SESMInstanceNode *result = 0;
    if (instanceID != -1) {
        for (U32 i = 0; i < mChannelCount; i++) {
            SESMInstanceNode *node = mChannels[i];
            if (node != 0 && node->mInstanceID == instanceID) {
                *index = i;
                result = node;
                break;
            }
        }
    }
    return result;
}

SESMInstanceNode *SESoundManager::GetPausedInstance(U32 instanceID, U32 *index)
{
    SESMInstanceNode *result = 0;
    if (instanceID != -1) {
        if (index == 0) {
            std::map<U32, SESMInstanceNode *>::iterator where = mPausedInstanceMap.find(instanceID);
            if (where != mPausedInstanceMap.end())
                result = (*where).second;
        } else {
            U32 count = mPausedInstances.size();
            for (U32 i = 0; i < count; i++) {
                SESMInstanceNode *node = mPausedInstances[i];
                if (node != 0 && node->mInstanceID == instanceID) {
                    *index = i;
                    result = node;
                    break;
                }
            }
        }
    } else {
        U32 count = mPausedInstances.size();
        for (U32 i = 0; i < count; i++)
            ;       // left over from something, as in the original
    }
    return result;
}

U32 SESoundManager::GetRandomOffset(SESample *sample)
{
    U32 result = 0;
    if (sample != 0)
        result = URound(mRandom.Generate() * sample->GetLengthInSamples());
    return result;
}

U32 SESoundManager::GetSampleID(U32 instanceID)
{
    U32 result = -1;
    U32 index = 0;
    mLock->Enter();
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0)
        result = node->mSampleID;
    mLock->Leave();
    return result;
}

U32 SESoundManager::GetSampleID(SESMInstanceNode *instance)
{
    U32 result = -1;
    if (instance != 0) {
        mLock->Enter();
        result = instance->mSampleID;
        mLock->Leave();
    }
    return result;
}

U32 SESoundManager::GetSampleRate(U32 instanceID)
{
    U32 index;
    mLock->Enter();
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    U32 result = 0;
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0) {
        if (node->mSample != 0)
            result = node->mSample->GetSampleRate();
        else
            result = (*mSamples[node->mSampleID].mInstances)[0]->mSample->GetSampleRate();
    }
    mLock->Leave();
    return result;
}

SESMInstanceNode *SESoundManager::GetAndReferenceSoundInstance(U32 instanceID)
{
    SESMInstanceNode *result = 0;
    if (instanceID != -1) {
        U32 index;
        mLock->Enter();
        result = GetPlayingInstance(instanceID, &index);
        if (result == 0)
            result = GetPausedInstance(instanceID, 0);
        if (result != 0)
            result->Reference();
        mLock->Leave();
    }
    return result;
}

S32 SESoundManager::GetTimeLeftInMilli(SESMInstanceNode *instance)
{
    S32 left;
    S32 total;
    if (instance->mSample->GetIsLooping() == true)
        left = -1;
    else
        mMixer->GetSamplePlayBackTime(instance->mSample, total, left);
    return left;
}

S32 SESoundManager::GetTimeLeftInMilli(U32 instanceID)
{
    S32 result = 0;
    U32 index;
    mLock->Enter();
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0)
        result = GetTimeLeftInMilli(node);
    mLock->Leave();
    return result;
}

S32 SESoundManager::GetTotalPlayTimeInMilli(U32 sampleID)
{
    S32 result = 0;
    mLock->Enter();
    if (GetNumberOfInstances(sampleID) > 0) {
        SESMInstanceNode *node = (*mSamples[sampleID].mInstances)[0];
        if (node != 0 && node->mSample != 0)
            result = GetTotalPlayTimeInMilli(node);
    }
    mLock->Leave();
    return result;
}

S32 SESoundManager::GetTotalPlayTimeInMilli(SESMInstanceNode *instance)
{
    S32 total;
    S32 left;
    if (instance->mSample->GetIsLooping() == true)
        total = -1;
    else
        mMixer->GetSamplePlayBackTime(instance->mSample, total, left);
    return total;
}

float SESoundManager::GetVolume(U32 instanceID)
{
    mLock->Enter();
    float result = GetVolume2(instanceID);
    mLock->Enter();     // the original's bug: it never leaves
    return result;
}

float SESoundManager::GetVolume2(U32 instanceID)
{
    U32 index;
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    float result;
    if (node != 0) {
        if (node->mSample != 0)
            result = node->mSample->GetVolume();
        else
            result = node->mVolume;
    } else
        result = 1.0f;
    return result;
}

float SESoundManager::GetVolume2(SESMInstanceNode *instance)
{
    float result = 1.0f;
    if (instance != 0) {
        if (instance->mSample != 0)
            result = instance->mSample->GetVolume();
        else
            result = instance->mVolume;
    }
    return result;
}

void SESoundManager::InitializeSoundsPool(U32 itemsPerChunk, U32 maximumChunks, U32 chunks)
{
    sSoundsPool.SetSize(itemsPerChunk, maximumChunks, chunks);
}

// our name
inline U32 AtMost(U32 value, U32 limit)
{
    if (limit < value)
        value = limit;
    return value;
}

U32 SESoundManager::Load(const UString &name, U32 category, U32 maxInstances)
{
    SampleEntry entry;
    std::vector<SESMInstanceNode *> *instances;
    UString filename(name);
    FSFileSpec *file;
    mSamples.size(), mSamples.size();       // for nothing, as in the destructor
    file = 0;
    U32 result = -1;
    SESMInstanceNode *node;

    mLock->Enter();
    if (category < mCategoryCount) {
        if (maxInstances > 0) {
            if (mPath->FindFile(filename, file) == keseOK) {
                instances = 0;
                for (result = 0; result < mSampleCount; result++) {
                    if (mSamples[result].mName == name) {
                        instances = mSamples[result].mInstances;
                        break;
                    }
                }
                if (instances == 0)
                    instances = new std::vector<SESMInstanceNode *>;
                maxInstances = AtMost(maxInstances, mChannelCount);
                if (instances->size() < maxInstances) {
                    for (U32 i = instances->size(); i < maxInstances; i++) {
                        node = GetNewSoundInstance();
                        node->mCategory = category;
                        node->mChannel = kSENoChannel;
                        node->mInstanceID = -1;
                        node->mSampleID = result;
                        node->mMaxInstances = maxInstances;
                        if (i != 0) {
                            node->mSample = 0;
                            mMixer->DuplicateSample(*(*instances)[0]->mSample, node->mSample);
                        } else {
                            node->mSample = new SESample;
                            node->mSample->LoadWaveData(file);
                        }
                        instances->push_back(node);
                    }
                }
                if (result == mSampleCount) {
                    entry.mName = name;
                    entry.mInstances = instances;
                    entry.mLoadCount = 1;
                    mSamples.push_back(entry);
                } else {
                    mSamples.begin()[result].mInstances = instances;
                    mSamples[result].mLoadCount++;
                }
                mSampleCount = mSamples.size();
                if (mCategories[category] == 0) {
                    mCategories[category] = new Category;
                    mCategories[category]->mMaxInstances = 0;
                    mCategories[category]->mInstanceCount = 0;
                    mCategories[category]->mPriority = -1;
                }
                delete file;
            }
        }
    }
    mLock->Leave();
    return result;
}

U32 SESoundManager::Play(U32 sampleID, float volume, float pan, float pitch, bool isLooping, char *name)
{
    SESMInstanceNode *node = PlayAndReturnReferencedNode(sampleID, volume, pan, pitch, isLooping, name);
    U32 result = -1;
    if (node != 0) {
        mLock->Enter();
        result = node->mInstanceID;
        node->Dereference();
        mLock->Leave();
    }
    return result;
}

SESMInstanceNode *SESoundManager::PlayAndReturnReferencedNode(U32 sampleID, float volume, float pan, float pitch,
                                                              bool isLooping, char *name)
{
    SESMInstanceNode *result = 0;
    if (mSamples.size() == 0 || sampleID > mSamples.size() - 1 || mSamples[sampleID].mInstances == 0)
        return 0;
    if (volume == 0.0f && !isLooping)
        return 0;

    U32 channel;
    mLock->Enter();
    if (GetNumberOfInstances(sampleID) >= GetMaxInstances(sampleID)
        || GetNumberOfCategoryInstances(sampleID) >= GetMaxCategoryInstances(sampleID))
        DumpNonPlayingChannels();
    if (GetNumberOfInstances(sampleID) < GetMaxInstances(sampleID)
        && GetNumberOfCategoryInstances(sampleID) < GetMaxCategoryInstances(sampleID)) {
        channel = GetFreeChannel();
        if (channel == -1)
            channel = DumpNonPlayingChannels();
        if (channel == -1)
            channel = DumpLowerPrioritySample(sampleID, isLooping);
        if (channel != -1)
            ReallyPlayIt(channel, sampleID, volume, pan, pitch, isLooping, result);
        else if (isLooping == true)
            AddNewSampleToPausedQueue(sampleID, volume, pan, pitch, result);
    } else {
        if (isLooping == true) {
            AddNewSampleToPausedQueue(sampleID, volume, pan, pitch, result);
        } else {
            if (GetNumberOfInstances(sampleID) >= GetMaxInstances(sampleID))
                channel = ReplaceNonLoopingInstance(sampleID);
            else
                channel = ReplaceCategoryInstance(sampleID);
            if (channel != -1)
                ReallyPlayIt(channel, sampleID, volume, pan, pitch, isLooping, result);
        }
    }
    mLock->Leave();
    return result;
}

U32 SESoundManager::ReallyPlayIt(U32 channel, U32 sampleID, float volume, float pan, float pitch, bool isLooping,
                                 SESMInstanceNode *&instance)
{
    U32 result = -1;
    instance = 0;
    U32 count = GetMaxInstances(sampleID);
    std::vector<SESMInstanceNode *> *instances = mSamples[sampleID].mInstances;
    if (instances != 0) {
        for (U32 i = 0; i < count; i++) {
            SESMInstanceNode *node = (*instances)[i];
            if (node->mChannel == kSENoChannel) {
                mMixer->StopChannel(channel);
                mMixer->StopChannel(node->mSample->GetMixerChannel());
                node->mSample->SetMixerChannel(-1);
                if (mMixer->SetChannelSample(channel, node->mSample) == keseOK) {
                    node->mInstanceID = mNextInstanceID++;
                    result = node->mInstanceID;
                    node->mSample->SetIsLooping(isLooping);
                    node->mIndex = i;
                    instance = node;
                    node->Reference();
                    if (isLooping)
                        mMixer->SetSampleOffset(node->mSample, GetRandomOffset(node->mSample));
                    mCategories[GetCategory(sampleID)]->mInstanceCount++;
                    node->mChannel = channel;
                    if (mChannels[channel] != 0)
                        mChannels[channel]->Dereference();
                    mChannels[channel] = node;
                    node->Reference();
                    SetVolume2(node, volume);
                    SetPan2(node, pan);
                    SetPitch2(node, pitch);
                    mMixer->PlayChannel(channel);
                    break;
                }
            }
        }
    }
    return result;
}

S32 SESoundManager::RegisterOneShotSound(U32 sampleID, U32 instanceID)
{
    U32 index;
    mLock->Enter();
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0 && node->mSample != 0) {
        OneShotSound sound;
        sound.mSample = node->mSample;
        sound.mSampleID = sampleID;
        sound.mInstanceID = instanceID;
        mOneShotSounds.push_back(sound);
    }
    mLock->Leave();
    return keseOK;
}

U32 SESoundManager::ReplaceCategoryInstance(U32 sampleID)
{
    U32 freeChannel = -1;
    U32 result = -1;
    U32 category = GetCategory(sampleID);
    bool hasSameSample = false;
    SESMInstanceNode *best = 0;
    for (U32 i = 0; i < mChannelCount; i++) {
        SESMInstanceNode *node = mChannels[i];
        if (node != 0) {
            if (node->mSampleID == sampleID) {
                hasSameSample = true;
                if (best == 0)
                    best = node;
                else if (GetTimeLeftInMilli(node) < GetTimeLeftInMilli(best))
                    best = node;
            } else if (!hasSameSample && node->mCategory == category) {
                if (best == 0)
                    best = node;
                else if (GetTimeLeftInMilli(node) < GetTimeLeftInMilli(best))
                    best = node;
            }
        } else
            freeChannel = i;
    }
    if (best != 0) {
        result = best->mChannel;
        if (result != kSENoChannel && result != kSEPausedChannel) {
            if (best->mSampleID == sampleID) {
                if (!best->mSample->GetIsLooping())
                    DumpChannel(result);
                else
                    result = -1;
            } else if (!best->mSample->GetIsLooping()) {
                DumpChannel(result);
            } else {
                AddInstanceToPausedQueue(best);
            }
        } else
            result = -1;
    }
    if (result == -1)
        result = freeChannel;
    return result;
}

U32 SESoundManager::ReplaceNonLoopingInstance(U32 sampleID)
{
    U32 result = -1;
    float lowest = SE_INAUDIBLE;
    for (U32 i = 0; i < mChannelCount; i++) {
        SESMInstanceNode *node = mChannels[i];
        if (node != 0 && node->mSampleID == sampleID && !node->mSample->GetIsLooping()
            && GetVolume2(node) < lowest) {
            result = i;
            lowest = GetVolume2(node);
        }
    }
    if (result != -1)
        DumpChannel(result);
    return result;
}

// Orders the queue (our name): the least important first, and of the same
// priority the quieter
class SESMPriorityOrder {
public:
    SESMPriorityOrder(SESoundManager *manager) { mManager = manager; }

    bool operator()(SESMInstanceNode *const &a, SESMInstanceNode *const &b) const;

private:
    SESoundManager *mManager;
};

bool SESMPriorityOrder::operator()(SESMInstanceNode *const &a, SESMInstanceNode *const &b) const
{
    if (mManager->GetCategoryPriority(a->mCategory) > mManager->GetCategoryPriority(b->mCategory))
        return true;
    if (mManager->GetCategoryPriority(a->mCategory) < mManager->GetCategoryPriority(b->mCategory))
        return false;
    return a->mVolume < b->mVolume;
}

U32 SESoundManager::Scavenger(void *inThisObject)
{
    std::vector<U32> freeChannels;
    std::vector<U32> unused;
    bool isDone = false;

    ES_VERIFY_AT(FILE_NAME, 2620, inThisObject != NULL);
    SESoundManager *self = (SESoundManager *)inThisObject;
    HANDLE exitEvent = *self->mScavengerThreadExitEvent;
    UMSetFloatingPointPrecision(_PC_53);
    do {
        if (UMGetFloatingPointPrecision() != _PC_53)
            UMSetFloatingPointPrecision(_PC_53);
        if (UMGetFloatingPointRoundingMode() != _RC_NEAR)
            UMSetFloatingPointRoundingMode(_RC_NEAR);
        self->UpdateOneShotSounds();
        switch (WaitForMultipleObjects(1, &exitEvent, FALSE, 1000)) {
        case WAIT_FAILED:
            GetLastError();
            break;
        case WAIT_TIMEOUT: {
            self->mLock->Enter();
            U32 channelCount = self->mChannelCount;
            if (freeChannels.size() != channelCount)
                freeChannels.resize(channelCount);
            U32 freeCount = 0;
            for (U32 i = 0; i < channelCount; i++) {
                SESMInstanceNode *node = self->mChannels[i];
                if (node == 0) {
                    freeChannels[freeCount++] = i;
                } else if ((self->GetVolume2(node) < SE_INAUDIBLE
                            || self->mMixer->IsChannelBusyPlaying(node->mSample->GetMixerChannel()) == kSEChannelFree)
                           && !node->mSample->GetIsLooping()) {
                    self->DumpChannel(i);
                    freeChannels[freeCount++] = i;
                } else if (node->mSample->GetIsLooping() == true && node->mChannel == i
                           && (self->mIsMuted || self->GetVolume2(node) < SE_INAUDIBLE)) {
                    self->AddInstanceToPausedQueue(node);
                    freeChannels[freeCount++] = i;
                }
            }

            // take the samples from the silent ones that wait
            S32 pausedCount = self->mIsMuted ? 0 : self->mPausedInstances.size();
            S32 j;
            for (j = 0; j < pausedCount; j++) {
                SESMInstanceNode *node = self->mPausedInstances[j];
                if (node->mSample != 0 && node->mSample->GetVolume() < SE_INAUDIBLE) {
                    node->mChannel = kSEPausedChannel;
                    node->mSample->SetMixerChannel(-1);
                    node->mSample->SetVolume(0.0f);
                    if (node->mIndex != -1 && self->mSamples[node->mSampleID].mInstances != 0) {
                        (*self->mSamples[node->mSampleID].mInstances)[node->mIndex] = GetNewSoundInstance();
                        (*self->mSamples[node->mSampleID].mInstances)[node->mIndex]->mSample = node->mSample;
                        (*self->mSamples[node->mSampleID].mInstances)[node->mIndex]->mSampleID = node->mSampleID;
                        (*self->mSamples[node->mSampleID].mInstances)[node->mIndex]->mCategory = node->mCategory;
                        (*self->mSamples[node->mSampleID].mInstances)[node->mIndex]->mMaxInstances =
                            node->mMaxInstances;
                        node->Dereference();
                    }
                    node->mIndex = -1;
                    node->mSample = 0;
                }
            }

            // give the free channels to the audible ones
            if (!self->mIsMuted) {
                S32 count = self->mPausedInstances.size();
                if (count != 0 && freeCount > 0) {
                    std::sort(self->mPausedInstances.begin(), self->mPausedInstances.end(), SESMPriorityOrder(self));
                    for (j = count - 1; j >= 0; j--) {
                        if (freeCount == 0)
                            break;
                        SESMInstanceNode *node = self->mPausedInstances[j];
                        float volume;
                        if (node->mSample != 0)
                            volume = node->mSample->GetVolume();
                        else
                            volume = node->mVolume;
                        if (volume > SE_INAUDIBLE) {
                            if (node->mSample != 0) {
                                self->mMixer->SetSampleOffset(node->mSample, self->GetRandomOffset(node->mSample));
                                self->mMixer->SetChannelSample(freeChannels[freeCount - 1], node->mSample);
                                self->mMixer->PlayChannel(freeChannels[freeCount - 1]);
                                node->mChannel = freeChannels[freeCount - 1];
                                if (self->mChannels[freeChannels[freeCount - 1]] != 0)
                                    self->mChannels[freeChannels[freeCount - 1]]->Dereference();
                                self->mChannels[freeChannels[freeCount - 1]] = node;
                                node->Reference();
                                self->mPausedInstances.erase(self->mPausedInstances.begin() + j);
                                freeCount--;
                                self->mPausedInstanceMap.erase(node->mInstanceID);
                                node->Dereference();
                                node->Dereference();
                            } else {
                                U32 sampleID = node->mSampleID;
                                U32 instanceCount = self->GetMaxInstances(sampleID);
                                std::vector<SESMInstanceNode *> *instances = self->mSamples[sampleID].mInstances;
                                if (instances != 0) {
                                    for (U32 k = 0; k < instanceCount; k++) {
                                        SESMInstanceNode *instance = (*instances)[k];
                                        if (instance->mChannel == kSENoChannel) {
                                            node->mSample = instance->mSample;
                                            instance->mSample = 0;
                                            node->mSample->SetIsLooping(true);
                                            node->mIndex = k;
                                            node->mChannel = freeChannels[freeCount - 1];
                                            if (self->mChannels[node->mChannel] != 0)
                                                self->mChannels[node->mChannel]->Dereference();
                                            self->mChannels[node->mChannel] = node;
                                            node->Reference();
                                            self->SetVolume2(node, node->mVolume);
                                            self->SetPan2(node, node->mPan);
                                            self->SetPitch2(node, node->mPitch);
                                            self->mMixer->SetSampleOffset(node->mSample,
                                                                          self->GetRandomOffset(node->mSample));
                                            self->mMixer->SetChannelSample(node->mChannel, node->mSample);
                                            self->mMixer->PlayChannel(node->mChannel);
                                            instance->Dereference();
                                            (*instances)[k] = node;
                                            node->Reference();
                                            node->Dereference();
                                            self->mPausedInstances.erase(self->mPausedInstances.begin() + j);
                                            freeCount--;
                                            self->mPausedInstanceMap.erase(node->mInstanceID);
                                            node->Dereference();
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            self->mLock->Leave();
            Sleep(1);
            break;
        }
        case WAIT_OBJECT_0:
            self->mScavengerThreadExitEvent->Clear();
            isDone = true;
            break;
        }
    } while (!isDone);
    self->mScavengerThreadFinishedEvent->Set();
    return 0;
}

U32 SESoundManager::SetCategoryPercentage(U32 category, float inPercent)
{
    ES_VERIFY_AT(FILE_NAME, 2930, inPercent >= 0.0 && inPercent <= 1.0);
    U32 count = URound(mChannelCount * inPercent);
    if (count == 0)
        count = 1;
    if (mCategories[category] == 0) {
        mCategories[category] = new Category;
        mCategories[category]->mInstanceCount = 0;
    }
    mCategories[category]->mMaxInstances = count;
    mCategories[category]->mPercentage = inPercent;
    return count;
}

S32 SESoundManager::SetMasterVolume(float volume)
{
    return mMixer->SetVolume(volume);
}

S32 SESoundManager::SetMaxChannels(U32 count)
{
    S32 result = keseOK;
    mLock->Enter();
    if (count == 0) {
        result = kErrorFailed;
    } else if (count != mChannelCount) {
        U32 i;
        for (i = 0; i < mChannels.size(); i++) {
            SESMInstanceNode *node = mChannels[i];
            if (node != 0) {
                if (node->mSample->GetIsLooping() == true)
                    AddInstanceToPausedQueue(node);
                else
                    DumpChannel(i);
            }
        }
        SEChannelDescription description;
        mMixer->DestroyChannels();
        result = mMixer->CreateChannels(count, &description);
        mChannelCount = count;
        for (i = 0; i < mChannels.size(); i++) {
            SESMInstanceNode *node = mChannels[i];
            if (node != 0)
                node->Dereference();
        }
        mChannels.clear();
        mChannels.resize(mChannelCount);
        for (i = 0; i < mChannelCount; i++)
            mChannels[i] = 0;
        for (i = 0; i < mCategories.size(); i++)
            SetCategoryPercentage(i, mCategories[i]->mPercentage);
    }
    mLock->Leave();
    return result;
}

void SESoundManager::SetPath(FSPath *path)
{
    if (mPath != 0)
        mPath->Dereference();
    mPath = path;
    if (mPath != 0)
        mPath->Reference();
}

S32 SESoundManager::SetPan(U32 instanceID, float pan)
{
    mLock->Enter();
    S32 result = SetPan2(instanceID, pan);
    mLock->Leave();
    return result;
}

S32 SESoundManager::SetPan(SESMInstanceNode *instance, float pan)
{
    mLock->Enter();
    S32 result = SetPan2(instance, pan);
    mLock->Leave();
    return result;
}

S32 SESoundManager::SetPan2(U32 instanceID, float pan)
{
    U32 index;
    S32 result = keseOK;
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0) {
        if (node->mSample != 0)
            result = node->mSample->SetPan(pan);
        else
            node->mPan = pan;
    }
    return result;
}

S32 SESoundManager::SetPan2(SESMInstanceNode *instance, float pan)
{
    S32 result = keseOK;
    if (instance != 0) {
        if (instance->mSample != 0)
            result = instance->mSample->SetPan(pan);
        else
            instance->mPan = pan;
    }
    return result;
}

S32 SESoundManager::SetPitch(U32 instanceID, float pitch)
{
    mLock->Enter();
    S32 result = SetPitch2(instanceID, pitch);
    mLock->Leave();
    return result;
}

S32 SESoundManager::SetPitch(SESMInstanceNode *instance, float pitch)
{
    mLock->Enter();
    S32 result = SetPitch2(instance, pitch);
    mLock->Leave();
    return result;
}

S32 SESoundManager::SetPitch2(U32 instanceID, float pitch)
{
    U32 index;
    S32 result = keseOK;
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0) {
        if (node->mSample != 0)
            result = node->mSample->SetPitch(pitch);
        else
            node->mPitch = pitch;
    }
    return result;
}

S32 SESoundManager::SetPitch2(SESMInstanceNode *instance, float pitch)
{
    S32 result = keseOK;
    if (instance != 0) {
        if (instance->mSample != 0)
            result = instance->mSample->SetPitch(pitch);
        else
            instance->mPitch = pitch;
    }
    return result;
}

S32 SESoundManager::SetCategoryPriority(U32 category, U32 priority)
{
    S32 result = -1;
    if (mCategories[category] != 0) {
        mCategories[category]->mPriority = priority;
        result = keseOK;
    }
    return result;
}

S32 SESoundManager::SetSoundParameters(U32 instanceID, float volume, float pan, float pitch)
{
    U32 index;
    S32 result = keseOK;
    mLock->Enter();
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0) {
        node->mVolume = volume;
        node->mPitch = pitch;
        node->mPan = pan;
        if (node->mSample != 0) {
            result = node->mSample->SetVolume(volume);
            if (result == keseOK) {
                result = node->mSample->SetPitch(pitch);
                if (result == keseOK)
                    result = node->mSample->SetPan(pan);
            }
        }
    } else
        result = keseOK;
    mLock->Leave();
    return result;
}

S32 SESoundManager::SetSoundParameters(SESMInstanceNode *instance, float volume, float pan, float pitch)
{
    S32 result = keseOK;
    if (instance != 0) {
        mLock->Enter();
        instance->mVolume = volume;
        instance->mPitch = pitch;
        instance->mPan = pan;
        if (instance->mSample != 0) {
            result = instance->mSample->SetVolume(volume);
            if (result == keseOK) {
                result = instance->mSample->SetPitch(pitch);
                if (result == keseOK)
                    result = instance->mSample->SetPan(pan);
            }
        }
        mLock->Leave();
    } else
        result = keseOK;
    return result;
}

S32 SESoundManager::SetVolume(U32 instanceID, float volume)
{
    mLock->Enter();
    S32 result = SetVolume2(instanceID, volume);
    mLock->Leave();
    return result;
}

S32 SESoundManager::SetVolume(SESMInstanceNode *instance, float volume)
{
    mLock->Enter();
    S32 result = SetVolume2(instance, volume);
    mLock->Leave();
    return result;
}

S32 SESoundManager::SetVolume2(U32 instanceID, float volume)
{
    U32 index;
    S32 result = keseOK;
    SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
    if (node == 0)
        node = GetPausedInstance(instanceID, 0);
    if (node != 0) {
        if (node->mSample != 0)
            result = node->mSample->SetVolume(volume);
        node->mVolume = volume;
    }
    return result;
}

S32 SESoundManager::SetVolume2(SESMInstanceNode *instance, float volume)
{
    S32 result = keseOK;
    if (instance != 0) {
        if (instance->mSample != 0)
            result = instance->mSample->SetVolume(volume);
        else
            instance->mVolume = volume;
    }
    return result;
}

S32 SESoundManager::Stop(U32 instanceID, bool atEnd)
{
    U32 index = 0;
    mPausedInstances.size(), mPausedInstances.size(), mPausedInstances.size();      // for nothing, as in the destructor
    if (instanceID != -1) {
        mLock->Enter();
        SESMInstanceNode *node = GetPlayingInstance(instanceID, &index);
        if (node != 0) {
            if (!atEnd) {
                mMixer->StopChannel(node->mSample->GetMixerChannel());
                mMixer->SetSampleOffset(node->mSample, 0);
                node->mChannel = kSENoChannel;
                mCategories[node->mCategory]->mInstanceCount--;
                if (mChannels[index] != 0)
                    mChannels[index]->Dereference();
                mChannels[index] = 0;
            } else
                node->mSample->SetIsLooping(false);
        } else {
            node = GetPausedInstance(instanceID, &index);
            if (node != 0) {
                if (node->mSample != 0) {
                    if (!atEnd) {
                        mMixer->StopChannel(node->mSample->GetMixerChannel());
                        mMixer->SetSampleOffset(node->mSample, 0);
                        node->mChannel = kSENoChannel;
                        mCategories[node->mCategory]->mInstanceCount--;
                        mPausedInstances.erase(mPausedInstances.begin() + index);
                        mPausedInstanceMap.erase(instanceID);
                        node->Dereference();
                        node->Dereference();
                    } else
                        node->mSample->SetIsLooping(false);
                } else {
                    mCategories[node->mCategory]->mInstanceCount--;
                    mPausedInstances.erase(mPausedInstances.begin() + index);
                    mPausedInstanceMap.erase(instanceID);
                    node->Dereference();
                    node->Dereference();
                }
            }
        }
        mLock->Leave();
    }
    return keseOK;
}

S32 SESoundManager::Stop(SESMInstanceNode *instance, bool atEnd)
{
    if (instance != 0) {
        mLock->Enter();
        U32 instanceID = instance->mInstanceID;
        mLock->Leave();
        if (instanceID != -1)
            Stop(instanceID, atEnd);
    }
    return keseOK;
}

S32 SESoundManager::StopAllOneShotSounds()
{
    mLock->Enter();
    std::vector<OneShotSound>::iterator i = mOneShotSounds.begin();
    while (i != mOneShotSounds.end()) {
        Stop((*i).mInstanceID, false);
        Unload((*i).mSampleID);
        i = mOneShotSounds.erase(i);
    }
    mLock->Leave();
    return keseOK;
}

S32 SESoundManager::Unload(U32 sampleID)
{
    if (mSamples.size() != 0 && sampleID <= mSamples.size() - 1 && mSamples[sampleID].mInstances != 0) {
        mLock->Enter();
        if (mSamples[sampleID].mLoadCount > 1) {
            mSamples[sampleID].mLoadCount--;
        } else {
            U32 i;
            mSamples[sampleID].mLoadCount = 0;
            i = 0;
            while (i < mPausedInstances.size()) {
                SESMInstanceNode *node = mPausedInstances[i];
                if (node != 0 && node->mSampleID == sampleID) {
                    std::map<U32, SESMInstanceNode *>::iterator paused = mPausedInstanceMap.find(node->mInstanceID);
                    mCategories[node->mCategory]->mInstanceCount--;
                    mPausedInstances.erase(mPausedInstances.begin() + i);
                    mPausedInstanceMap.erase(paused);
                    node->Dereference();
                    node->Dereference();
                } else
                    i++;
            }
            for (i = 0; i < mChannelCount; i++) {
                if (mChannels[i] != 0 && mChannels[i]->mSampleID == sampleID)
                    DumpChannel(i);
            }
            std::vector<SESMInstanceNode *> *instances = mSamples[sampleID].mInstances;
            U32 count = GetMaxInstances(sampleID);
            if (instances != 0) {
                for (i = 0; i < count; i++) {
                    delete (*instances)[i]->mSample;
                    (*instances)[i]->mSample = 0;
                    (*instances)[i]->Dereference();
                }
                delete instances;
                mSamples[sampleID].mInstances = 0;
            }
        }
        mLock->Leave();
        return keseOK;
    }
    return kErrorFailed;
}

void SESoundManager::UpdateOneShotSounds()
{
    mLock->Enter();
    std::vector<OneShotSound>::iterator i = mOneShotSounds.begin();
    while (i != mOneShotSounds.end()) {
        if (mMixer->IsChannelBusyPlaying((*i).mSample->GetMixerChannel()) == kSEChannelBusy) {
            ++i;
        } else {
            Unload((*i).mSampleID);
            i = mOneShotSounds.erase(i);
        }
    }
    mLock->Leave();
}
