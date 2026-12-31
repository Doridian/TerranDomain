// What Miles does for src/mss/MilesMixer.cpp, whose rules these functions have. The levels were measured: a constant
// sound played by Miles under Wine, at each volume and pan.
#include <math.h>

#include <mutex>

#include "Mixer.h"

#include "Wave.h"

#include "../platform/Modules.h"
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/FSMemoryFile.h"
#include "../../src/lle/PIMModule.h"
#include "../../src/lle/SESample.h"
#include "../../src/lle/SPIM.h"
#include "../../src/lle/UFloat.h"
#include "../../src/lle/UReferenceCounter.h"

enum { kChannels = 32 };            // Miles' says 16 where DirectSound has none in hardware, and up to 64 where it has

// A sound file, which all samples of it share.
class SampleData : public UReferenceCounter {
public:
    explicit SampleData(std::vector<unsigned char> &&file) : mWave(std::move(file)) {}

    Wave mWave;
};

struct Channel {
    SESample *mSample;
    SampleData *mData;
    bool mIsPlaying;
    bool mIsLooping;
    double mPosition;               // in the file's frames
    float mRate;                    // the file's frames in one of ours
    float mVolume;
    float mSides[2];                // how much of it goes left and right
};

static std::mutex sLock;            // for all below, which the output's thread uses, too
static Channel sChannels[kChannels];
static U32 sChannelCount;
static std::vector<SoundSource *> sSources;
static float sMasterVolume = 1.0f;  // as it was set
static float sVolume = 1.0f;        // and as it sounds

// --- the levels, which are Miles'

static float LevelOf(float volume)      // 0 to 1
{
    S32 level = min(127, max(0, URound(volume * 127.0f)));
    return level == 127 ? 1.0f : level / 128.0f;
}

static float SideOf(S32 share)          // 0 to 127, the middle and all above it full
{
    return share >= 63 ? 1.0f : share * 2 / 129.0f;
}

static void SetLevels(Channel &channel)
{
    S32 pan = min(127, max(0, URound((channel.mSample->GetPan() + 1.0f) * 127.0f * 0.5f)));
    channel.mVolume = LevelOf(channel.mSample->GetVolume());
    channel.mSides[0] = SideOf(127 - pan);
    channel.mSides[1] = SideOf(pan);
    channel.mIsLooping = channel.mSample->GetIsLooping();
    channel.mRate = channel.mData->mWave.GetRate() * channel.mSample->GetPitch() / kSoundRate;
}

// --- mixing

// Between the second and the third of four values that follow each other (Catmull and Rom's curve)
static float Between(const float *at, float part)
{
    float a = at[3] - at[0] + 3.0f * (at[1] - at[2]);
    float b = 2.0f * at[0] - 5.0f * at[1] + 4.0f * at[2] - at[3];
    return at[1] + 0.5f * part * (at[2] - at[0] + part * (b + part * a));
}

static float ValueAt(const Channel &channel, S32 frame, U32 side)
{
    S32 frames = (S32)channel.mData->mWave.GetFrames();
    if (channel.mIsLooping)
        frame = (frame % frames + frames) % frames;
    return frame < 0 ? 0.0f : channel.mData->mWave.Get(frame, side);
}

static void MixChannel(Channel &channel, float *to, U32 frames)
{
    U32 length = (U32)channel.mData->mWave.GetFrames();
    U32 sides = channel.mData->mWave.GetChannels();
    float levels[2] = { channel.mVolume * channel.mSides[0] * sVolume, channel.mVolume * channel.mSides[1] * sVolume };
    for (; frames > 0; frames--, to += 2) {
        if (channel.mPosition >= length) {
            if (!channel.mIsLooping) {
                channel.mIsPlaying = false;
                return;
            }
            channel.mPosition = fmod(channel.mPosition, length);
        }
        S32 frame = (S32)channel.mPosition;
        float part = (float)(channel.mPosition - frame);
        float values[2];
        for (U32 side = 0; side < sides; side++) {
            if (part == 0.0f)
                values[side] = ValueAt(channel, frame, side);
            else {
                float around[4];
                for (S32 i = 0; i < 4; i++)
                    around[i] = ValueAt(channel, frame + i - 1, side);
                values[side] = Between(around, part);
            }
        }
        to[0] += values[0] * levels[0];
        to[1] += values[sides - 1] * levels[1];
        channel.mPosition += channel.mRate;
    }
}

void SoundMix(float *to, unsigned int frames)
{
    std::lock_guard<std::mutex> lock(sLock);
    memset(to, 0, frames * 2 * sizeof(float));
    for (U32 i = 0; i < sChannelCount; i++) {
        if (sChannels[i].mIsPlaying)
            MixChannel(sChannels[i], to, frames);
    }
    for (SoundSource *source : sSources)
        source->Mix(to, frames);
    for (U32 i = 0; i < frames * 2; i++)
        to[i] = min(1.0f, max(-1.0f, to[i]));
}

void SoundAddSource(SoundSource *source)
{
    std::lock_guard<std::mutex> lock(sLock);
    sSources.push_back(source);
}

void SoundRemoveSource(SoundSource *source)
{
    std::lock_guard<std::mutex> lock(sLock);
    for (size_t i = sSources.size(); i-- > 0;) {
        if (sSources[i] == source)
            sSources.erase(sSources.begin() + i);
    }
}

// --- the plug-in's functions

static UString &Name()
{
    static UString sName("Miles Sound System Mixer");       // the original's: a setting has it
    return sName;
}

static const UString &GetPluginName() { return Name(); }
static U32 GetPluginType() { return kPluginSound; }
static bool IsPluginValid() { return true; }

static Channel *ChannelOf(const SESample *sample)
{
    U32 channel = sample->GetMixerChannel();
    return channel < sChannelCount ? &sChannels[channel] : NULL;
}

static S32 StopLocked(U32 index)
{
    if (index >= sChannelCount)
        return kErrorOutOfRange;
    Channel &channel = sChannels[index];
    if (channel.mSample == NULL)
        return kErrorNotRunning;
    channel.mSample->SetMixerChannel(-1);
    channel.mData->Dereference();
    channel = Channel();
    return keseOK;
}

static S32 StopChannel(U32 channel)
{
    std::lock_guard<std::mutex> lock(sLock);
    return StopLocked(channel);
}

static S32 StopAllChannels()
{
    std::lock_guard<std::mutex> lock(sLock);
    for (U32 i = 0; i < sChannelCount; i++)
        StopLocked(i);
    return keseOK;
}

static S32 CreateChannels(U32 count, SEChannelDescription *)
{
    std::lock_guard<std::mutex> lock(sLock);
    if (sChannelCount != 0)
        return kErrorAlreadyDone;
    sChannelCount = min(count, (U32)kChannels);
    return keseOK;
}

static S32 DestroyChannels()
{
    StopAllChannels();
    std::lock_guard<std::mutex> lock(sLock);
    sChannelCount = 0;
    return keseOK;
}

static S32 ActivateMixer()
{
    if (!SoundOpenOutput())
        return kErrorNative;
    return CreateChannels(kChannels, NULL);
}

static S32 DeactivateMixer()
{
    SoundCloseOutput();
    return DestroyChannels();
}

static void DeleteWaveData(SESample *sample)
{
    if (sample->GetMixerChannel() != (U32)-1)
        StopChannel(sample->GetMixerChannel());
    SampleData *data = (SampleData *)sample->GetData();
    if (data != NULL) {
        data->Dereference();
        sample->SetData(NULL);
    }
}

static S32 DuplicateSample(const SESample &sample, SESample *&copy)
{
    SampleData *data = (SampleData *)sample.GetData();
    copy = new SESample(sample);
    if (data != NULL)
        data->Reference();
    copy->SetData(data);
    return keseOK;
}

static U32 GetChannelCount() { return sChannelCount; }
static float GetCPUUsage() { return 0.0f; }
static IDirectSound *GetDirectSoundInterface() { return NULL; }
static U32 GetHighestTimerDelay() { return 0; }
static U32 GetMaximumChannelCount() { return kChannels; }

static S32 GetSamplePlayBackTime(SESample *sample, S32 &total, S32 &left)
{
    std::lock_guard<std::mutex> lock(sLock);
    Channel *channel = ChannelOf(sample);
    total = 0;
    left = 0;
    if (channel == NULL || channel->mSample == NULL)
        return kErrorNative;
    double rate = channel->mRate * kSoundRate / 1000.0;
    total = (S32)(channel->mData->mWave.GetFrames() / rate);
    left = max(0, total - (S32)(channel->mPosition / rate));
    return keseOK;
}

// Both in bytes, a whole frame's
static U32 GetSampleOffset(SESample *sample)
{
    std::lock_guard<std::mutex> lock(sLock);
    Channel *channel = ChannelOf(sample);
    return channel != NULL && channel->mData != NULL ? (U32)channel->mPosition * channel->mData->mWave.GetBytes() : 0;
}

static S32 SetSampleOffset(SESample *sample, U32 offset)
{
    std::lock_guard<std::mutex> lock(sLock);
    Channel *channel = ChannelOf(sample);
    if (channel != NULL && channel->mData != NULL)
        channel->mPosition = offset / channel->mData->mWave.GetBytes();
    return keseOK;
}

static float GetVolume() { return sMasterVolume; }
static void InitializeMixer(GEWindow *) {}

static S32 IsBusyLocked(U32 channel)
{
    if (channel >= sChannelCount)
        return kErrorOutOfRange;
    return sChannels[channel].mIsPlaying ? kSEChannelBusy : kSEChannelFree;
}

static S32 IsChannelBusyPlaying(U32 channel)
{
    std::lock_guard<std::mutex> lock(sLock);
    return IsBusyLocked(channel);
}

static S32 LoadWaveData(FSFileSpec *file, SESample *sample)
{
    std::vector<unsigned char> bytes;
    U32 size = 0;
    FSMemoryFile *memoryFile = dynamic_cast<FSMemoryFile *>(file);
    if (memoryFile != NULL) {
        S32 result = memoryFile->GetLength(size);
        if (result != keseOK)
            return result;
        bytes.assign(memoryFile->GetData(), memoryFile->GetData() + size);
    } else {
        U32 read = 0;
        bool wasOpen = file->GetIsOpen();
        if (!wasOpen && file->Open(kfsaRead) != keseOK)
            return kErrorNative;
        file->GetLength(size);
        bytes.resize(size);
        file->SetPosition(0, kFSFromStart, false);
        S32 result = file->Read(bytes.data(), size, read);
        if (!wasOpen)
            file->Close();
        if (result != keseOK || read != size)
            return kErrorNative;
    }
    SampleData *data = new SampleData(std::move(bytes));
    if (!data->mWave.IsValid() || data->mWave.GetFrames() == 0) {
        data->Dereference();
        return kErrorFailed;
    }
    sample->SetFilename(file->GetFile());
    sample->SetData(data);
    sample->SetLengthInBytes(size);
    sample->SetLengthInSamples(size / data->mWave.GetBytes());
    sample->SetSampleBits(data->mWave.GetBytes());
    sample->SetSampleRate(data->mWave.GetRate());
    return keseOK;
}

static S32 MixAhead() { return keseOK; }

static S32 PlayChannel(U32 channel)
{
    std::lock_guard<std::mutex> lock(sLock);
    if (channel >= sChannelCount)
        return kErrorOutOfRange;
    if (sChannels[channel].mSample == NULL)
        return kErrorNotFound;
    if (sChannels[channel].mIsPlaying)
        return kErrorAlreadyDone;
    if (sChannels[channel].mPosition >= sChannels[channel].mData->mWave.GetFrames())
        sChannels[channel].mPosition = 0.0;
    sChannels[channel].mIsPlaying = true;
    return keseOK;
}

static bool ProcessMessage(U32, void *, void *) { return true; }

static S32 SetChannelSample(U32 index, SESample *sample)
{
    std::lock_guard<std::mutex> lock(sLock);
    S32 result = IsBusyLocked(index);
    if (result != kSEChannelFree)
        return result;
    if (sample != NULL && sample->GetMixerChannel() != (U32)-1)
        return sample->GetMixerChannel() == index ? keseOK : kErrorNotSupported;
    StopLocked(index);
    if (sample != NULL && sample->GetData() != NULL) {
        Channel &channel = sChannels[index];
        channel.mSample = sample;
        channel.mData = (SampleData *)sample->GetData();
        channel.mData->Reference();
        sample->SetMixerChannel(index);
        SetLevels(channel);
    }
    return keseOK;
}

static S32 SetLatency(U32) { return keseOK; }

static void Update(SESample *sample)
{
    Channel *channel = ChannelOf(sample);
    if (channel != NULL && channel->mSample != NULL)
        SetLevels(*channel);
}

static void SetSampleLooping(SESample *sample, bool isLooping)
{
    std::lock_guard<std::mutex> lock(sLock);
    sample->SetTheIsLooping(isLooping);
    Update(sample);
}

static S32 SetSamplePan(SESample *sample, float pan)
{
    std::lock_guard<std::mutex> lock(sLock);
    sample->SetThePan(pan);
    Update(sample);
    return keseOK;
}

static S32 SetSamplePitch(SESample *sample, float pitch)
{
    std::lock_guard<std::mutex> lock(sLock);
    sample->SetThePitch(pitch);
    Update(sample);
    return keseOK;
}

static S32 SetSampleVolume(SESample *sample, float volume)
{
    std::lock_guard<std::mutex> lock(sLock);
    sample->SetTheVolume(volume);
    Update(sample);
    return keseOK;
}

static S32 SetVolume(float volume)
{
    if (volume < 0.0f || volume > 1.0f)
        return kErrorOutOfRange;
    std::lock_guard<std::mutex> lock(sLock);
    sMasterVolume = volume;
    sVolume = LevelOf(volume);
    return keseOK;
}

#include "../silent/SoundFunctions.h"

void SoundRegister() { PlatformAddPlugin("Miles Sound System Mixer.dll", Find); }
