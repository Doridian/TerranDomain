// The sound plug-in: SEMixer's functions done with the Miles Sound System. The
// file's name and those of the statics are ours.
#define DINKUM_BODIES           // the vector's members are all in this file
#include "Miles.h"

#include "../common/StaticAssert.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSMemoryFile.h"
#include "../lle/FileSystem.h"
#include "../lle/GEWindow.h"
#include "../lle/SESample.h"
#include "../lle/TSScheduler.h"
#include "../lle/UFloat.h"
#include "../lle/UReferenceCounter.h"

#include <dsound.h>
#include <stdio.h>
#include <string.h>

#include <vector>

#define EXPORT extern "C" __declspec(dllexport)
#define DEFAULT_CHANNEL_COUNT 16
#define MAX_CHANNEL_COUNT 64
#define LOADING_LATENCY 500     // milliseconds
#define DEFAULT_LATENCY 0xffffffff

// A sound file in memory, which all samples of it share.
class SampleData : public UReferenceCounter {
public:
    SampleData(void *data) { mData = data; }
    virtual ~SampleData()
    {
        if (mData != 0)
            AIL_mem_free_lock(mData);
    }

    void *mData;
};

ASSERT_SIZE(SampleData, 0xc);

struct Channel {
    AILSample *mHandle;
    SESample *mSample;
};

EXPORT S32 SPIMActivateMixer();
EXPORT S32 SPIMCreateChannels(U32 count, SEChannelDescription *description);
EXPORT S32 SPIMDeactivateMixer();
EXPORT S32 SPIMDestroyChannels();
EXPORT S32 SPIMIsChannelBusyPlaying(U32 channel);
EXPORT S32 SPIMSetLatency(U32 milliseconds);
EXPORT void SPIMSetSampleLooping(SESample *sample, bool isLooping);
EXPORT S32 SPIMSetSamplePan(SESample *sample, float pan);
EXPORT S32 SPIMSetSamplePitch(SESample *sample, float pitch);
EXPORT S32 SPIMSetSampleVolume(SESample *sample, float volume);
EXPORT S32 SPIMStopChannel(U32 channel);

static const float kMilesMaximum = 127.0f;       // of a volume and a pan

static std::vector<Channel> sChannels;
static UString sName("Miles Sound System Mixer");
static float sVolume = 1.0f;
static U32 sType = ' snd';
static AILSample *sLoadingSample;       // for asking about a file
static TSCriticalSection *sLoadingLock;
static U32 sFragmentSize;
static U32 sMixFragmentCount;
static U32 sFragmentCount;
static GEWindow *sWindow;
static IDirectSound *sDirectSound;
static AILDigitalDriver *sDriver;
static HWND sWindowHandle;
static U32 sMaximumChannelCount;
static bool sIsActive;

BOOL WINAPI DllMain(HINSTANCE, DWORD, void *)
{
    return TRUE;
}

EXPORT const UString &PIMGetName()
{
    return sName;
}

EXPORT U32 PIMGetType()
{
    return sType;
}

EXPORT bool PIMIsValid()
{
    bool result;
    if (SPIMActivateMixer() == keseOK) {
        result = true;
        SPIMDeactivateMixer();
    } else
        result = false;
    return result;
}

S32 SPIMActivateMixer()
{
    S32 result;
    SEChannelDescription description;
    UString redist = gStartupVolume + gStartupDirectory + "redist\\win32";
    AIL_set_redist_directory(redist);
    RegisterAILShutdown();
    AIL_startup();
    AIL_set_preference(kAILUseWaveOut, 0);
    AIL_set_preference(kAILMixerChannels, 64);
    sDriver = AIL_open_digital_driver(22050, 16, 2, 1);
    if (sDriver != 0) {
        TSScheduler::CreateCriticalSection(sLoadingLock);
        AIL_set_DirectSound_HWND(sDriver, sWindowHandle);

        AILSample *sample = AIL_allocate_sample_handle(sDriver);
        AIL_get_DirectSound_info(sample, &sDirectSound, 0);
        sDirectSound->AddRef();
        DSCAPS caps;
        caps.dwSize = sizeof(caps);
        sDirectSound->GetCaps(&caps);
        sMaximumChannelCount = caps.dwFreeHwMixingAllBuffers;
        if (sMaximumChannelCount > MAX_CHANNEL_COUNT || sMaximumChannelCount == 0)
            sMaximumChannelCount = DEFAULT_CHANNEL_COUNT;
        AIL_release_sample_handle(sample);

        sLoadingSample = AIL_allocate_sample_handle(sDriver);
        sIsActive = true;
        SPIMCreateChannels(sMaximumChannelCount, &description);
        sFragmentSize = AIL_get_preference(kAILFragmentSize);
        sMixFragmentCount = AIL_get_preference(kAILMixFragmentCount);
        sFragmentCount = AIL_get_preference(kAILFragmentCount);
        result = keseOK;
    } else {
        AIL_last_error();
        result = kErrorNative;
    }
    return result;
}

S32 SPIMCreateChannels(U32 count, SEChannelDescription *)
{
    if (sChannels.size() == 0) {
        if (count > sMaximumChannelCount)
            count = sMaximumChannelCount;
        sChannels.resize(count);
        for (U32 i = 0; i < count; i++) {
            sChannels[i].mSample = 0;
            const std::vector<Channel>::iterator &channel = sChannels.begin() + i;
            channel->mHandle = AIL_allocate_sample_handle(sDriver);
        }
        return keseOK;
    }
    return kErrorAlreadyDone;
}

S32 SPIMDeactivateMixer()
{
    S32 result = SPIMDestroyChannels();
    if (result == keseOK) {
        AIL_release_sample_handle(sLoadingSample);
        sDirectSound->Release();
        AIL_close_digital_driver(sDriver);
        AIL_shutdown();
        TSScheduler::DestroyCriticalSection(sLoadingLock);
        sDriver = 0;
        sDirectSound = 0;
        sMaximumChannelCount = 0;
        sIsActive = false;
    } else {
        ESGetNativeError();
        result = kErrorFailed;
    }
    return result;
}

EXPORT void SPIMDeleteWaveData(SESample *sample)
{
    if (sample->GetMixerChannel() != -1)
        SPIMStopChannel(sample->GetMixerChannel());
    SampleData *data = (SampleData *)sample->GetData();
    if (data != 0) {
        data->Dereference();
        sample->SetData(0);
    }
}

S32 SPIMDestroyChannels()
{
    for (U32 i = 0; i < sChannels.size(); i++) {
        AIL_end_sample(sChannels[i].mHandle);
        AIL_release_sample_handle(sChannels[i].mHandle);
    }
    sChannels.clear();
    return keseOK;
}

EXPORT S32 SPIMDuplicateSample(const SESample &sample, SESample *&copy)
{
    SampleData *data = (SampleData *)sample.GetData();
    SESample *duplicate = new SESample(sample);
    data->Reference();
    duplicate->SetData(data);
    copy = duplicate;
    return keseOK;
}

EXPORT U32 SPIMGetChannelCount()
{
    return sChannels.size();
}

EXPORT float SPIMGetCPUUsage()
{
    return AIL_digital_CPU_percent(sDriver) * 0.01f;
}

EXPORT IDirectSound *SPIMGetDirectSoundInterface()
{
    return sDirectSound;
}

EXPORT U32 SPIMGetHighestTimerDelay()
{
    return AIL_get_timer_highest_delay();
}

EXPORT U32 SPIMGetMaximumChannelCount()
{
    return sMaximumChannelCount;
}

EXPORT U32 SPIMGetSampleOffset(SESample *sample)
{
    U32 result = 0;
    if (sample->GetMixerChannel() != -1)
        result = AIL_sample_position(sChannels[sample->GetMixerChannel()].mHandle);
    return result;
}

EXPORT S32 SPIMGetSamplePlayBackTime(SESample *sample, S32 &total, S32 &left)
{
    if (sample->GetMixerChannel() != -1) {
        AIL_sample_ms_position(sChannels[sample->GetMixerChannel()].mHandle, &total, &left);
        left = total - left;
        return keseOK;
    }
    total = 0;
    left = 0;
    return kErrorNative;
}

EXPORT float SPIMGetVolume()
{
    return sVolume;
}

EXPORT void SPIMInitializeMixer(GEWindow *window)
{
    sWindow = window;
    sWindowHandle = window->GetOSRepresentation();
}

S32 SPIMIsChannelBusyPlaying(U32 channel)
{
    if (channel < sChannels.size()) {
        if (sChannels[channel].mSample != 0)
            return AIL_sample_status(sChannels[channel].mHandle) == kAILSamplePlaying ? kSEChannelBusy : kSEChannelFree;
        return kSEChannelFree;
    }
    return kErrorOutOfRange;
}

EXPORT S32 SPIMLoadWaveData(FSFileSpec *file, SESample *sample)
{
    FSMemoryFile *memoryFile = dynamic_cast<FSMemoryFile *>(file);
    void *data = 0;
    U32 size = 0;
    S32 result;

    // While it reads, more is mixed ahead.
    sLoadingLock->Enter();
    U32 latency = AIL_get_preference(kAILMixFragmentCount) * sFragmentSize;
    SPIMSetLatency(LOADING_LATENCY);
    if (memoryFile == 0) {
        char path[256];
        sprintf(path, "%s", (const char *)(file->GetVolume() + file->GetDirectory() + file->GetFile()));
        size = AIL_file_size(path);
        data = AIL_file_read(path, 0);
        if (data != 0)
            result = keseOK;
        else {
            AIL_last_error();
            result = kErrorNative;
        }
    } else {
        result = memoryFile->GetLength(size);
        if (result == keseOK) {
            data = AIL_mem_alloc_lock(size);
            if (data != 0)
                memcpy(data, memoryFile->GetData(), size);
            else
                result = kErrorNoMemory;
        }
    }
    SPIMSetLatency(latency);

    if (result == keseOK) {
        AIL_init_sample(sLoadingSample);
        if (AIL_set_named_sample_file(sLoadingSample, file->GetFile(), data, size, 0) != 0) {
            U32 granularity = AIL_sample_granularity(sLoadingSample);
            sample->SetFilename(file->GetFile());
            sample->SetData(new SampleData(data));
            sample->SetLengthInBytes(size);
            sample->SetLengthInSamples(size / granularity);
            sample->SetSampleBits(granularity);
            sample->SetSampleRate(AIL_sample_playback_rate(sLoadingSample));
        } else {
            AIL_mem_free_lock(data);
            result = kErrorFailed;
        }
    }
    sLoadingLock->Leave();
    return result;
}

EXPORT S32 SPIMMixAhead()
{
    AIL_serve();
    return keseOK;
}

EXPORT S32 SPIMPlayChannel(U32 channel)
{
    if (channel < sChannels.size()) {
        if (sChannels[channel].mSample != 0) {
            if (AIL_sample_status(sChannels[channel].mHandle) != kAILSamplePlaying) {
                AIL_start_sample(sChannels[channel].mHandle);
                return keseOK;
            }
            return kErrorAlreadyDone;
        }
        return kErrorNotFound;
    }
    return kErrorOutOfRange;
}

EXPORT bool SPIMProcessMessage(U32, void *, void *)
{
    return true;
}

EXPORT S32 SPIMSetChannelSample(U32 channel, SESample *sample)
{
    SampleData *data = (SampleData *)sample->GetData();
    S32 result = SPIMIsChannelBusyPlaying(channel);
    if (result == kSEChannelFree) {
        if (sample != 0) {
            if (sample->GetMixerChannel() == -1) {
                SPIMStopChannel(channel);
                (sChannels.begin() + channel)->mSample = sample;
                sample->SetMixerChannel(channel);
                AIL_init_sample((sChannels.begin() + channel)->mHandle);
                AIL_set_named_sample_file((sChannels.begin() + channel)->mHandle, sample->GetFilename(), data->mData,
                                          sample->GetLengthInBytes(), 0);
                SPIMSetSampleLooping(sample, sample->GetIsLooping());
                SPIMSetSamplePan(sample, sample->GetPan());
                SPIMSetSamplePitch(sample, sample->GetPitch());
                SPIMSetSampleVolume(sample, sample->GetVolume());
                result = keseOK;
            } else
                result = sample->GetMixerChannel() == channel ? keseOK : kErrorNotSupported;
        } else {
            SPIMStopChannel(channel);
            result = keseOK;
        }
    }
    return result;
}

S32 SPIMSetLatency(U32 milliseconds)
{
    if (milliseconds != DEFAULT_LATENCY) {
        U32 count = milliseconds / sFragmentSize;
        if (count > sFragmentCount)
            count = sFragmentCount;
        AIL_set_preference(kAILMixFragmentCount, count);
    } else
        AIL_set_preference(kAILMixFragmentCount, sMixFragmentCount);
    AIL_serve();
    return keseOK;
}

void SPIMSetSampleLooping(SESample *sample, bool isLooping)
{
    sample->SetTheIsLooping(isLooping);
    if (sample->GetMixerChannel() != -1) {
        S32 count;
        if (isLooping)
            count = 0;
        else
            count = 1;
        AIL_set_sample_loop_count(sChannels[sample->GetMixerChannel()].mHandle, count);
    }
}

EXPORT S32 SPIMSetSampleOffset(SESample *sample, U32 offset)
{
    if (sample->GetMixerChannel() != -1)
        AIL_set_sample_position(sChannels[sample->GetMixerChannel()].mHandle, offset);
    return keseOK;
}

S32 SPIMSetSamplePan(SESample *sample, float pan)
{
    sample->SetThePan(pan);
    if (sample->GetMixerChannel() != -1) {
        S32 value = URound((pan + 1.0f) * kMilesMaximum * 0.5f);
        value = __min(127, __max(value, 0));
        AIL_set_sample_pan(sChannels[sample->GetMixerChannel()].mHandle, value);
    }
    return keseOK;
}

S32 SPIMSetSamplePitch(SESample *sample, float pitch)
{
    sample->SetThePitch(pitch);
    if (sample->GetMixerChannel() != -1)
        AIL_set_sample_playback_rate(sChannels[sample->GetMixerChannel()].mHandle,
                                     URound(sample->GetSampleRate() * pitch));
    return keseOK;
}

S32 SPIMSetSampleVolume(SESample *sample, float volume)
{
    sample->SetTheVolume(volume);
    if (sample->GetMixerChannel() != -1)
        AIL_set_sample_volume(sChannels[sample->GetMixerChannel()].mHandle, URound(kMilesMaximum * volume));
    return keseOK;
}

EXPORT S32 SPIMSetVolume(float volume)
{
    if (volume >= 0.0f && volume <= 1.0f) {
        AIL_set_digital_master_volume(sDriver, URound(kMilesMaximum * volume));
        sVolume = volume;
        return keseOK;
    }
    return kErrorOutOfRange;
}

EXPORT S32 SPIMStopAllChannels()
{
    S32 result = keseOK;
    for (U32 i = 0; i < sChannels.size(); i++) {
        result = SPIMStopChannel(i);
        if (result == kErrorNative) {
            ESGetNativeError();
            break;
        }
    }
    return result;
}

S32 SPIMStopChannel(U32 channel)
{
    if (channel < sChannels.size()) {
        SESample *sample = sChannels[channel].mSample;
        if (sample != 0) {
            AIL_end_sample(sChannels[channel].mHandle);
            sample->SetMixerChannel(-1);
            sChannels[channel].mSample = 0;
            return keseOK;
        }
        return kErrorNotRunning;
    }
    return kErrorOutOfRange;
}
