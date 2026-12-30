// A sound plug-in (src/lle/SPIM.h) that plays nothing. A sound that is started is over at once, unless it is one that goes
// on, so whoever waits for a channel gets it.
#include "Plugins.h"

#include "../platform/Modules.h"
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/FSFileSpec.h"
#include "../../src/lle/PIMModule.h"
#include "../../src/lle/SESample.h"
#include "../../src/lle/SPIM.h"

enum { kChannels = 32 };

static SESample *sSamples[kChannels];
static U32 sChannelCount;
static float sVolume = 1.0f;

static UString &Name()
{
    static UString sName("Miles Sound System Mixer");       // the original's
    return sName;
}

static const UString &GetPluginName() { return Name(); }
static U32 GetPluginType() { return kPluginSound; }
static bool IsPluginValid() { return true; }

static S32 CreateChannels(U32 count, SEChannelDescription *)
{
    if (sChannelCount != 0)
        return kErrorAlreadyDone;
    sChannelCount = count < kChannels ? count : kChannels;
    return keseOK;
}

static S32 DestroyChannels()
{
    memset(sSamples, 0, sizeof(sSamples));
    sChannelCount = 0;
    return keseOK;
}

static S32 ActivateMixer() { return CreateChannels(kChannels, NULL); }
static S32 DeactivateMixer() { return DestroyChannels(); }

static S32 StopChannel(U32 channel)
{
    if (channel >= sChannelCount)
        return kErrorOutOfRange;
    if (sSamples[channel] == NULL)
        return kErrorNotRunning;
    sSamples[channel]->SetMixerChannel(-1);
    sSamples[channel] = NULL;
    return keseOK;
}

static S32 StopAllChannels()
{
    for (U32 i = 0; i < sChannelCount; i++)
        StopChannel(i);
    return keseOK;
}

static void DeleteWaveData(SESample *sample)
{
    if (sample->GetMixerChannel() != (U32)-1)
        StopChannel(sample->GetMixerChannel());
}

static S32 DuplicateSample(const SESample &sample, SESample *&copy)
{
    copy = new SESample(sample);
    return keseOK;
}

static U32 GetChannelCount() { return sChannelCount; }
static float GetCPUUsage() { return 0.0f; }
static IDirectSound *GetDirectSoundInterface() { return NULL; }
static U32 GetHighestTimerDelay() { return 0; }
static U32 GetMaximumChannelCount() { return kChannels; }

static S32 GetSamplePlayBackTime(SESample *, S32 &total, S32 &left)
{
    total = 0;
    left = 0;
    return keseOK;
}

static U32 GetSampleOffset(SESample *) { return 0; }
static float GetVolume() { return sVolume; }
static void InitializeMixer(GEWindow *) {}

static S32 IsChannelBusyPlaying(U32 channel)
{
    if (channel >= sChannelCount)
        return kErrorOutOfRange;
    return sSamples[channel] != NULL && sSamples[channel]->GetIsLooping() ? kSEChannelBusy : kSEChannelFree;
}

static U32 Get(const unsigned char *at, U32 size)
{
    U32 value = 0;
    while (size-- > 0)
        value = value << 8 | at[size];
    return value;
}

// how long it is, from a wave file's header
static S32 LoadWaveData(FSFileSpec *file, SESample *sample)
{
    unsigned char header[64];
    U32 size = 0;
    U32 read = 0;
    bool wasOpen = file->GetIsOpen();
    if (!wasOpen && file->Open(kfsaRead) != keseOK)
        return kErrorNative;
    file->GetLength(size);
    file->SetPosition(0, kFSFromStart, false);
    file->Read(header, sizeof(header), read);
    if (!wasOpen)
        file->Close();
    U32 granularity = 1;
    U32 rate = 22050;
    if (read >= 36 && memcmp(header, "RIFF", 4) == 0 && memcmp(header + 12, "fmt ", 4) == 0) {
        rate = Get(header + 24, 4);
        granularity = Get(header + 32, 2);
    }
    sample->SetFilename(file->GetFile());
    sample->SetLengthInBytes(size);
    sample->SetLengthInSamples(granularity != 0 ? size / granularity : 0);
    sample->SetSampleBits(granularity);
    sample->SetSampleRate(rate);
    return keseOK;
}

static S32 MixAhead() { return keseOK; }

static S32 PlayChannel(U32 channel)
{
    if (channel >= sChannelCount)
        return kErrorOutOfRange;
    return sSamples[channel] != NULL ? keseOK : kErrorNotFound;
}

static bool ProcessMessage(U32, void *, void *) { return true; }

static S32 SetChannelSample(U32 channel, SESample *sample)
{
    S32 result = IsChannelBusyPlaying(channel);
    if (result != kSEChannelFree)
        return result;
    if (sample != NULL && sample->GetMixerChannel() != (U32)-1)
        return sample->GetMixerChannel() == channel ? keseOK : kErrorNotSupported;
    StopChannel(channel);
    if (sample != NULL) {
        sSamples[channel] = sample;
        sample->SetMixerChannel(channel);
    }
    return keseOK;
}

static S32 SetLatency(U32) { return keseOK; }
static void SetSampleLooping(SESample *sample, bool isLooping) { sample->SetTheIsLooping(isLooping); }
static S32 SetSampleOffset(SESample *, U32) { return keseOK; }

static S32 SetSamplePan(SESample *sample, float pan)
{
    sample->SetThePan(pan);
    return keseOK;
}

static S32 SetSamplePitch(SESample *sample, float pitch)
{
    sample->SetThePitch(pitch);
    return keseOK;
}

static S32 SetSampleVolume(SESample *sample, float volume)
{
    sample->SetTheVolume(volume);
    return keseOK;
}

static S32 SetVolume(float volume)
{
    if (volume < 0.0f || volume > 1.0f)
        return kErrorOutOfRange;
    sVolume = volume;
    return keseOK;
}

static FARPROC Find(const char *name)
{
    static const struct {
        const char *mName;
        FARPROC mFunction;
    } kFunctions[] = {
        { "PIMGetName", (FARPROC)GetPluginName }, { "PIMGetType", (FARPROC)GetPluginType },
        { "PIMIsValid", (FARPROC)IsPluginValid },
#define FUNCTION(name) { "SPIM" #name, (FARPROC)name }
        FUNCTION(ActivateMixer), FUNCTION(CreateChannels), FUNCTION(DeactivateMixer), FUNCTION(DeleteWaveData),
        FUNCTION(DestroyChannels), FUNCTION(DuplicateSample), FUNCTION(GetCPUUsage), FUNCTION(GetChannelCount),
        FUNCTION(GetDirectSoundInterface), FUNCTION(GetHighestTimerDelay), FUNCTION(GetMaximumChannelCount),
        FUNCTION(GetSampleOffset), FUNCTION(GetSamplePlayBackTime), FUNCTION(GetVolume), FUNCTION(InitializeMixer),
        FUNCTION(IsChannelBusyPlaying), FUNCTION(LoadWaveData), FUNCTION(MixAhead), FUNCTION(PlayChannel),
        FUNCTION(ProcessMessage), FUNCTION(SetChannelSample), FUNCTION(SetLatency), FUNCTION(SetSampleLooping),
        FUNCTION(SetSampleOffset), FUNCTION(SetSamplePan), FUNCTION(SetSamplePitch), FUNCTION(SetSampleVolume),
        FUNCTION(SetVolume), FUNCTION(StopAllChannels), FUNCTION(StopChannel)
#undef FUNCTION
    };
    for (const auto &function : kFunctions)
        if (strcmp(function.mName, name) == 0)
            return function.mFunction;
    return NULL;
}

void SilentRegisterSound() { PlatformAddPlugin("Miles Sound System Mixer.dll", Find); }
