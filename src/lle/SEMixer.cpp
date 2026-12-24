#include "SEMixer.h"

#include "ErrorSystem.h"

#include <algorithm>

std::vector<SEMixer *> SEMixer::sMixers;
SEMixer *SEMixer::sActiveMixer;

SEMixer::SEMixer(PIMModule *module, GEWindow *window)
{
    mModule = module;
    sMixers.push_back(this);
    mActivateMixer = (SPIMActivateMixerFunction)module->GetEntry("SPIMActivateMixer");
    mCreateChannels = (SPIMCreateChannelsFunction)module->GetEntry("SPIMCreateChannels");
    mDeactivateMixer = (SPIMDeactivateMixerFunction)module->GetEntry("SPIMDeactivateMixer");
    mDeleteWaveData = (SPIMDeleteWaveDataFunction)module->GetEntry("SPIMDeleteWaveData");
    mDestroyChannels = (SPIMDestroyChannelsFunction)module->GetEntry("SPIMDestroyChannels");
    mDuplicateSample = (SPIMDuplicateSampleFunction)module->GetEntry("SPIMDuplicateSample");
    mGetChannelCount = (SPIMGetChannelCountFunction)module->GetEntry("SPIMGetChannelCount");
    mGetCPUUsage = (SPIMGetCPUUsageFunction)module->GetEntry("SPIMGetCPUUsage");
    mGetDirectSoundInterface =
        (SPIMGetDirectSoundInterfaceFunction)module->GetEntry("SPIMGetDirectSoundInterface");
    mGetHighestTimerDelay = (SPIMGetHighestTimerDelayFunction)module->GetEntry("SPIMGetHighestTimerDelay");
    mGetMaximumChannelCount = (SPIMGetMaximumChannelCountFunction)module->GetEntry("SPIMGetMaximumChannelCount");
    mGetSamplePlayBackTime = (SPIMGetSamplePlayBackTimeFunction)module->GetEntry("SPIMGetSamplePlayBackTime");
    mGetSampleOffset = (SPIMGetSampleOffsetFunction)module->GetEntry("SPIMGetSampleOffset");
    mGetVolume = (SPIMGetVolumeFunction)module->GetEntry("SPIMGetVolume");
    mInitializeMixer = (SPIMInitializeMixerFunction)module->GetEntry("SPIMInitializeMixer");
    mIsChannelBusyPlaying = (SPIMIsChannelBusyPlayingFunction)module->GetEntry("SPIMIsChannelBusyPlaying");
    mLoadWaveData = (SPIMLoadWaveDataFunction)module->GetEntry("SPIMLoadWaveData");
    mPlayChannel = (SPIMPlayChannelFunction)module->GetEntry("SPIMPlayChannel");
    mProcessMessage = (SPIMProcessMessageFunction)module->GetEntry("SPIMProcessMessage");
    mSetChannelSample = (SPIMSetChannelSampleFunction)module->GetEntry("SPIMSetChannelSample");
    mMixAhead = (SPIMMixAheadFunction)module->GetEntry("SPIMMixAhead");
    mSetLatency = (SPIMSetLatencyFunction)module->GetEntry("SPIMSetLatency");
    mSetSampleOffset = (SPIMSetSampleOffsetFunction)module->GetEntry("SPIMSetSampleOffset");
    mSetSampleLooping = (SPIMSetSampleLoopingFunction)module->GetEntry("SPIMSetSampleLooping");
    mSetSamplePan = (SPIMSetSamplePanFunction)module->GetEntry("SPIMSetSamplePan");
    mSetSamplePitch = (SPIMSetSamplePitchFunction)module->GetEntry("SPIMSetSamplePitch");
    mSetSampleVolume = (SPIMSetSampleVolumeFunction)module->GetEntry("SPIMSetSampleVolume");
    mSetVolume = (SPIMSetVolumeFunction)module->GetEntry("SPIMSetVolume");
    mStopAllChannels = (SPIMStopAllChannelsFunction)module->GetEntry("SPIMStopAllChannels");
    mStopChannel = (SPIMStopChannelFunction)module->GetEntry("SPIMStopChannel");
    InitializeMixer(window);
    mConductor.SetMixer(this);
}

SEMixer::~SEMixer()
{
    if (this == sActiveMixer) {
        mConductor.SetConductorState(kSEConductorOff);
        DeactivateMixer();
        sActiveMixer = 0;
    }
    std::vector<SEMixer *>::iterator i = std::find(sMixers.begin(), sMixers.end(), this);
    if (i != sMixers.end())
        sMixers.erase(i);
    mModule->Unload();
}

S32 SEMixer::GetMixer(U32 index, SEMixer *&mixer)
{
    if (index < sMixers.size()) {
        mixer = sMixers[index];
        return keseOK;
    }
    return kErrorOutOfRange;
}

S32 SEMixer::UseMixer(SEMixer *mixer)
{
    S32 result = keseOK;

    if (sActiveMixer != 0) {
        result = sActiveMixer->mConductor.SetConductorState(kSEConductorOff);
        if (result == keseOK) {
            result = sActiveMixer->DeactivateMixer();
            if (result == keseOK)
                sActiveMixer = 0;
            else
                result = kErrorFailed;
        } else
            result = kErrorFailed;
    }
    if (result == keseOK && mixer != 0) {
        result = mixer->ActivateMixer();
        if (result == keseOK)
            sActiveMixer = mixer;
        else
            result = kErrorFailed;
    }
    return result;
}
