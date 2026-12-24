// SEMixer: a sound plug-in, which mixes and plays samples in its channels, and
// the music's conductor (lle's exports).
#ifndef LLE_SEMIXER_H
#define LLE_SEMIXER_H

#include "../common/StaticAssert.h"
#include "PIMModule.h"
#include "SEConductor.h"
#include "SPIM.h"

#include <vector>

class LLE_API SEMixer {
public:
    static SEMixer *GetActiveMixer() { return sActiveMixer; }
    static U32 GetCount() { return sMixers.size(); }
    static S32 GetMixer(U32 index, SEMixer *&mixer);
    static S32 UseMixer(SEMixer *mixer);        // 0 for none

    SEConductor &GetConductor() { return mConductor; }
    float GetCPUUsage() { return mGetCPUUsage(); }
    IDirectSound *GetDirectSoundInterface() { return mGetDirectSoundInterface(); }
    const UString &GetName() { return mModule->GetName(); }
    bool IsValid() { return mModule->IsValid(); }
    bool ProcessMessage(U32 message, void *wParam, void *lParam) { return mProcessMessage(message, wParam, lParam); }

private:
    friend class SEConductor;
    friend class SESample;
    friend class SESoundManager;
    friend S32 InitializeMixers(const FSFileSpec &directory, GEWindow *window);
    friend void SEShutdown(bool);

    SEMixer(PIMModule *module, GEWindow *window);
    ~SEMixer();

    S32 ActivateMixer() { return mActivateMixer(); }
    S32 CreateChannels(U32 count, SEChannelDescription *description) { return mCreateChannels(count, description); }
    S32 DeactivateMixer() { return mDeactivateMixer(); }
    S32 DestroyChannels() { return mDestroyChannels(); }
    void DeleteWaveData(SESample *sample) { mDeleteWaveData(sample); }
    S32 DuplicateSample(const SESample &sample, SESample *&copy) { return mDuplicateSample(sample, copy); }
    U32 GetChannelCount() const { return mGetChannelCount(); }
    U32 GetHighestTimerDelay() const { return mGetHighestTimerDelay(); }
    U32 GetMaximumChannelCount() const { return mGetMaximumChannelCount(); }
    // in milliseconds
    S32 GetSamplePlayBackTime(SESample *sample, S32 &total, S32 &left)
    {
        return mGetSamplePlayBackTime(sample, total, left);
    }
    U32 GetSampleOffset(SESample *sample) { return mGetSampleOffset(sample); }
    float GetVolume() const { return mGetVolume(); }
    void InitializeMixer(GEWindow *window) { mInitializeMixer(window); }
    S32 IsChannelBusyPlaying(U32 channel) { return mIsChannelBusyPlaying(channel); }
    S32 LoadWaveData(FSFileSpec *file, SESample *sample) { return mLoadWaveData(file, sample); }
    S32 MixAhead() { return mMixAhead(); }
    S32 PlayChannel(U32 channel) { return mPlayChannel(channel); }
    S32 SetChannelSample(U32 channel, SESample *sample) { return mSetChannelSample(channel, sample); }
    S32 SetLatency(U32 milliseconds) { return mSetLatency(milliseconds); }
    void SetSampleLooping(SESample *sample, bool isLooping) { mSetSampleLooping(sample, isLooping); }
    S32 SetSampleOffset(SESample *sample, U32 offset) { return mSetSampleOffset(sample, offset); }
    S32 SetSamplePan(SESample *sample, float pan) { return mSetSamplePan(sample, pan); }
    S32 SetSamplePitch(SESample *sample, float pitch) { return mSetSamplePitch(sample, pitch); }
    S32 SetSampleVolume(SESample *sample, float volume) { return mSetSampleVolume(sample, volume); }
    S32 SetVolume(float volume) { return mSetVolume(volume); }
    S32 StopAllChannels() { return mStopAllChannels(); }
    S32 StopChannel(U32 channel) { return mStopChannel(channel); }

    SEConductor mConductor;
    PIMModule *mModule;
    SPIMActivateMixerFunction mActivateMixer;
    SPIMCreateChannelsFunction mCreateChannels;
    SPIMDeactivateMixerFunction mDeactivateMixer;
    SPIMDeleteWaveDataFunction mDeleteWaveData;
    SPIMDestroyChannelsFunction mDestroyChannels;
    SPIMDuplicateSampleFunction mDuplicateSample;
    SPIMGetChannelCountFunction mGetChannelCount;
    SPIMGetCPUUsageFunction mGetCPUUsage;
    SPIMGetDirectSoundInterfaceFunction mGetDirectSoundInterface;
    SPIMGetHighestTimerDelayFunction mGetHighestTimerDelay;
    SPIMGetMaximumChannelCountFunction mGetMaximumChannelCount;
    SPIMGetSamplePlayBackTimeFunction mGetSamplePlayBackTime;
    SPIMGetSampleOffsetFunction mGetSampleOffset;
    SPIMGetVolumeFunction mGetVolume;
    SPIMInitializeMixerFunction mInitializeMixer;
    SPIMIsChannelBusyPlayingFunction mIsChannelBusyPlaying;
    SPIMLoadWaveDataFunction mLoadWaveData;
    SPIMMixAheadFunction mMixAhead;
    SPIMPlayChannelFunction mPlayChannel;
    SPIMProcessMessageFunction mProcessMessage;
    SPIMSetChannelSampleFunction mSetChannelSample;
    SPIMSetLatencyFunction mSetLatency;
    SPIMSetSampleLoopingFunction mSetSampleLooping;
    SPIMSetSampleOffsetFunction mSetSampleOffset;
    SPIMSetSamplePanFunction mSetSamplePan;
    SPIMSetSamplePitchFunction mSetSamplePitch;
    SPIMSetSampleVolumeFunction mSetSampleVolume;
    SPIMSetVolumeFunction mSetVolume;
    SPIMStopAllChannelsFunction mStopAllChannels;
    SPIMStopChannelFunction mStopChannel;

    static std::vector<SEMixer *> sMixers;
    static SEMixer *sActiveMixer;
};

ASSERT_SIZE(SEMixer, 0x100);

#endif
