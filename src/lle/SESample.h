// SESample: a sound that's loaded, and how it's to be played. A channel of the
// mixer's plays it (lle's exports).
#ifndef LLE_SESAMPLE_H
#define LLE_SESAMPLE_H

#include "../common/StaticAssert.h"
#include "SEMixer.h"
#include "UString.h"

class LLE_API SESample {
public:
    SESample() : mFilename(0x40)
    {
        mMixer = SEMixer::GetActiveMixer();
        mData = 0;
        mMixerChannel = -1;
        mVolume = 1.0f;
        mPan = 0.0f;
        mPitch = 1.0f;
        mLengthInBytes = 0;
        mLengthInSamples = 0;
        mSampleBits = 0;
        mSampleRate = 0;
        mIsLooping = false;
    }
    // without the data
    SESample(const SESample &other) : mFilename(other.mFilename)
    {
        mMixer = other.mMixer;
        mData = 0;
        mMixerChannel = -1;
        mVolume = other.mVolume;
        mPan = other.mPan;
        mPitch = other.mPitch;
        mLengthInBytes = other.mLengthInBytes;
        mLengthInSamples = other.mLengthInSamples;
        mSampleBits = other.mSampleBits;
        mSampleRate = other.mSampleRate;
        mIsLooping = other.mIsLooping;
    }
    ~SESample() { mMixer->DeleteWaveData(this); }

    void *GetData() const { return mData; }
    const UString &GetFilename() const { return mFilename; }
    bool GetIsLooping() const { return mIsLooping; }
    U32 GetLengthInBytes() const { return mLengthInBytes; }
    U32 GetLengthInSamples() const { return mLengthInSamples; }
    U32 GetMixerChannel() const { return mMixerChannel; }
    float GetPan() const { return mPan; }
    float GetPitch() const { return mPitch; }
    U32 GetSampleBits() const { return mSampleBits; }
    U32 GetSampleOffset() { return mMixer->GetSampleOffset(this); }
    U32 GetSampleRate() const { return mSampleRate; }
    float GetVolume() const { return mVolume; }

    S32 LoadWaveData(FSFileSpec *file) { return mMixer->LoadWaveData(file, this); }
    // these also change what a channel is playing
    void SetIsLooping(bool isLooping) { mMixer->SetSampleLooping(this, isLooping); }
    S32 SetOffset(U32 offset) { return mMixer->SetSampleOffset(this, offset); }
    S32 SetPan(float pan) { return mMixer->SetSamplePan(this, pan); }               // -1 to 1
    S32 SetPitch(float pitch) { return mMixer->SetSamplePitch(this, pitch); }       // a factor
    S32 SetVolume(float volume) { return mMixer->SetSampleVolume(this, volume); }   // 0 to 1

    // for the mixer: these only set the fields
    void SetData(void *data) { mData = data; }
    void SetFilename(const UString &filename) { mFilename = filename; }
    void SetLengthInBytes(U32 length) { mLengthInBytes = length; }
    void SetLengthInSamples(U32 length) { mLengthInSamples = length; }
    void SetMixerChannel(U32 channel) { mMixerChannel = channel; }
    void SetSampleBits(U32 bits) { mSampleBits = bits; }
    void SetSampleRate(U32 rate) { mSampleRate = rate; }
    void SetTheIsLooping(bool isLooping) { mIsLooping = isLooping; }
    void SetThePan(float pan) { mPan = pan; }
    void SetThePitch(float pitch) { mPitch = pitch; }
    void SetTheVolume(float volume) { mVolume = volume; }

private:
    UString mFilename;
    void *mData;                // the plug-in's: SampleData in the only one
    SEMixer *mMixer;
    float mPan;
    float mPitch;
    float mVolume;
    U32 mMixerChannel;          // -1 for none
    U32 mLengthInBytes;
    U32 mLengthInSamples;
    U32 mSampleBits;            // the granularity: channels * bytes, not bits
    U32 mSampleRate;
    bool mIsLooping;
};

ASSERT_SIZE(SESample, 0x3c);

#endif
