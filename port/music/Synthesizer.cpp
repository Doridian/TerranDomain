#include "Synthesizer.h"

#include <math.h>
#include <string.h>

#include <algorithm>

static const float kRange = 96.0f;              // decibels from the top of an envelope to its end
static const float kPi = 3.14159265f;
static const float kLeastPan = 0.0031f;         // what the far side still gets of a sound

static float GainOf(float decibels) { return powf(10.0f, decibels / 20.0f); }
static float SecondsOf(float timecents) { return timecents <= Articulation::kNoTime ? 0.0f : powf(2.0f, timecents / 1200.0f); }
static float HertzOf(float cents) { return 440.0f * powf(2.0f, (cents - 6900.0f) / 1200.0f); }
static float SquareOf(float value) { return value * value / (127.0f * 127.0f); }        // how volume and velocity count

// --- reverb: eight lines that feed each other, the high tones fading sooner. Where the first echoes come from and when,
// their levels and the sum of all were measured with a click.

struct Line {
    float mTime;                    // in seconds
    unsigned int mFrom, mTo;        // sides
    float mSign;
};

static const Line kReverb[] = { { 0.03272f, 0, 1, -1.0f }, { 0.03889f, 1, 1, 1.0f }, { 0.04529f, 0, 0, 1.0f },
                                { 0.05136f, 1, 0, 1.0f },  { 0.05381f, 1, 0, -1.0f }, { 0.06102f, 0, 0, 1.0f },
                                { 0.06393f, 1, 1, 1.0f },  { 0.07594f, 0, 1, 1.0f } };

Reverb::Reverb() : mDry(1.0f), mWet(0.0f)
{
    for (int i = 0; i < kLines; i++)
        mLines[i].resize((size_t)(kReverb[i].mTime * kMusicRate));
    Clear();
    Set(0.0f, -10.0f, 1.0f, 0.001f);            // as DirectMusic's is at first
}

void Reverb::Set(float gain, float mix, float seconds, float highRatio)
{
    static const float kEnergy = 1.29f;         // of all echoes of a click in the middle, on each side
    seconds = std::max<float>(0.001f, seconds);
    highRatio = std::min<float>(0.999f, std::max<float>(0.001f, highRatio));
    float energy = 0.0f;
    for (int i = 0; i < kLines; i++) {
        mFeedback[i] = powf(0.001f, kReverb[i].mTime / seconds);        // 60 decibels down after the time
        float high = powf(0.001f, kReverb[i].mTime / (seconds * highRatio)) / mFeedback[i];
        mDamping[i] = (1.0f - high) / (1.0f + high);            // a filter of one pole with that much at the top
        energy += mFeedback[i] * mFeedback[i] / kLines;
    }
    // each side hears four of the eight lines, which have the energy of all echoes
    float wet = std::min<float>(1.0f, GainOf(mix));
    mDry = GainOf(gain) * sqrtf(1.0f - wet * wet);
    mWet = GainOf(gain) * wet * kEnergy * sqrtf((1.0f - energy) / (kLines / 2));
}

void Reverb::Clear()
{
    for (int i = 0; i < kLines; i++) {
        std::fill(mLines[i].begin(), mLines[i].end(), 0.0f);
        mAt[i] = 0;
        mLast[i] = 0.0f;
    }
}

void Reverb::Process(float *values, unsigned int frames)
{
    for (; frames > 0; frames--, values += 2) {
        float out[kLines], sum = 0.0f, sides[2] = { 0.0f, 0.0f };
        for (int i = 0; i < kLines; i++) {
            float value = mLines[i][mAt[i]];
            sides[kReverb[i].mTo] += value * kReverb[i].mSign;
            mLast[i] = value + (mLast[i] - value) * mDamping[i];
            out[i] = mLast[i] * mFeedback[i];
            sum += out[i];
        }
        sum *= 2.0f / kLines;                   // so that none is lost: each line gets as much from all others
        for (int i = 0; i < kLines; i++) {
            mLines[i][mAt[i]] = values[kReverb[i].mFrom] + out[i] - sum;
            if (++mAt[i] == mLines[i].size())
                mAt[i] = 0;
        }
        values[0] = values[0] * mDry + sides[0] * mWet;
        values[1] = values[1] * mDry + sides[1] * mWet;
    }
}

// --- the synthesizer

Synthesizer::Synthesizer() : mVolume(1.0f), mHasReverb(true), mAge(0)
{
    memset(mVoices, 0, sizeof(mVoices));
    for (Channel &channel : mChannels) {
        Channel first = { NULL, NULL, 100.0f, 127.0f, 64.0f, 0.0f, 0.0f };
        channel = first;
    }
}

void Synthesizer::SetInstrument(unsigned int channel, const InstrumentFile *file, const Instrument *instrument)
{
    if (channel < kMusicChannels) {
        mChannels[channel].mFile = file;
        mChannels[channel].mInstrument = instrument;
    }
}

void Synthesizer::SetController(unsigned int channel, unsigned int controller, float value)
{
    if (channel >= kMusicChannels)
        return;
    switch (controller) {
    case 1: mChannels[channel].mWheel = value; break;
    case 7: mChannels[channel].mVolume = value; break;
    case 10: mChannels[channel].mPan = value; break;
    case 11: mChannels[channel].mExpression = value; break;
    }
}

void Synthesizer::SetPitchBend(unsigned int channel, float value)
{
    if (channel < kMusicChannels)
        mChannels[channel].mBend = (value - 8192.0f) / 8192.0f * 2.0f;      // two half tones each way
}

// A free one, else the one that has been fading the longest, else the oldest
Synthesizer::Voice &Synthesizer::FreeVoice()
{
    Voice *best = &mVoices[0];
    for (Voice &voice : mVoices) {
        if (voice.mState == Voice::kFree)
            return voice;
        bool isEnding = voice.mState >= Voice::kRelease, isBestEnding = best->mState >= Voice::kRelease;
        if (isEnding != isBestEnding ? isEnding : voice.mAge < best->mAge)
            best = &voice;
    }
    return *best;
}

void Synthesizer::StartNote(unsigned int number, int key, int velocity, unsigned int id)
{
    if (number >= kMusicChannels || mChannels[number].mInstrument == NULL || velocity <= 0)
        return;
    const Channel &channel = mChannels[number];
    const Region *region = channel.mInstrument->Find(key, velocity);
    if (region == NULL)
        return;
    for (Voice &voice : mVoices) {              // those that this one ends
        if (voice.mState != Voice::kFree && voice.mChannel == number &&
            ((region->mGroup != 0 && voice.mRegion->mGroup == region->mGroup) ||
             (!region->mIsOverlapping && voice.mKey == key && voice.mRegion == region)))
            voice.mState = Voice::kStop;
    }
    const Articulation &sound = region->mArticulation;
    Voice &voice = FreeVoice();
    voice.mState = Voice::kAttack;
    voice.mId = id;
    voice.mChannel = number;
    voice.mKey = key;
    voice.mAge = ++mAge;
    voice.mRegion = region;
    voice.mSample = &channel.mFile->GetSample(region->mSample);
    voice.mPosition = 0.0;
    voice.mStep = pow(2.0, (key - region->mKey) / 12.0) * voice.mSample->mRate / kMusicRate;
    voice.mGain = region->mGain * SquareOf((float)velocity);
    float attack = SecondsOf(sound.mAttack + sound.mAttackByVelocity * velocity / 127.0f);
    float decay = SecondsOf(sound.mDecay + sound.mDecayByKey * key / 127.0f);
    voice.mAttack = 0.0f;
    voice.mAttackStep = 1.0f / std::max<float>(1.0f, attack * kMusicRate);
    voice.mDecayStep = kRange / std::max<float>(1.0f, decay * kMusicRate);
    voice.mReleaseStep = kRange / std::max<float>(0.01f * kMusicRate, SecondsOf(sound.mRelease) * kMusicRate);
    voice.mLevel = 0.0f;
    voice.mSustain = kRange * (1.0f - sound.mSustain);
    voice.mVibrato = 0.0;
    voice.mVibratoStep = HertzOf(sound.mVibratoRate) * 2.0 * kPi / kMusicRate;
    voice.mVibratoWait = (unsigned int)(SecondsOf(sound.mVibratoDelay) * kMusicRate);
    voice.mLast[0] = voice.mLast[1] = -1.0f;
}

void Synthesizer::EndNote(unsigned int id)
{
    for (Voice &voice : mVoices) {
        if ((voice.mState == Voice::kAttack || voice.mState == Voice::kDecay) && voice.mId == id) {
            // one that is still rising falls from where it is
            if (voice.mState == Voice::kAttack)
                voice.mLevel = voice.mAttack > 0.0f ? std::min<float>(kRange, -20.0f * log10f(voice.mAttack)) : kRange;
            voice.mState = Voice::kRelease;
        }
    }
}

void Synthesizer::EndAllNotes()
{
    for (Voice &voice : mVoices)
        EndNote(voice.mId);
}

void Synthesizer::Silence()
{
    for (Voice &voice : mVoices)
        voice.mState = Voice::kFree;
    mReverb.Clear();
}

void Synthesizer::MixVoice(Voice &voice, float *to, unsigned int frames)
{
    const Channel &channel = mChannels[voice.mChannel];
    const Region &region = *voice.mRegion;
    const Articulation &sound = region.mArticulation;

    // where the envelope is after this block
    float envelope = 1.0f;
    if (voice.mState == Voice::kAttack) {
        voice.mAttack += voice.mAttackStep * frames;
        if (voice.mAttack >= 1.0f)
            voice.mState = Voice::kDecay;
        else
            envelope = voice.mAttack;
    } else if (voice.mState == Voice::kDecay)
        voice.mLevel = std::min<float>(voice.mSustain, voice.mLevel + voice.mDecayStep * frames);
    else
        voice.mLevel += (voice.mState == Voice::kStop ? kRange / (0.005f * kMusicRate) : voice.mReleaseStep) * frames;
    if (voice.mState != Voice::kAttack)
        envelope = GainOf(-voice.mLevel);
    bool isLast = voice.mLevel >= kRange;
    if (isLast)
        envelope = 0.0f;

    double step = voice.mStep;
    float cents = channel.mBend * 100.0f;
    if (voice.mVibratoWait > frames)
        voice.mVibratoWait -= frames;
    else {
        float wave = (float)sin(voice.mVibrato);
        cents += wave * (sound.mVibratoPitch + sound.mVibratoPitchByWheel * channel.mWheel / 127.0f);
        if (sound.mVibratoVolume != 0.0f)
            envelope *= GainOf(wave * sound.mVibratoVolume);
        voice.mVibrato = fmod(voice.mVibrato + voice.mVibratoStep * frames, 2.0 * kPi);
    }
    if (cents != 0.0f)
        step *= pow(2.0, cents / 1200.0);

    float gain = envelope * voice.mGain * SquareOf(channel.mVolume) * SquareOf(channel.mExpression);
    float pan = std::min<float>(1.0f - kLeastPan, std::max<float>(kLeastPan, channel.mPan / 127.0f));
    float gains[2] = { gain * sqrtf(1.0f - pan), gain * sqrtf(pan) }, steps[2];
    for (int side = 0; side < 2; side++) {
        if (voice.mLast[side] < 0.0f)           // a new one: from nothing if it rises slowly
            voice.mLast[side] = voice.mState == Voice::kAttack ? 0.0f : gains[side];
        steps[side] = (gains[side] - voice.mLast[side]) / frames;
    }

    const std::vector<short> &values = voice.mSample->mValues;
    size_t length = values.size();
    size_t end = region.mLoopLength > 0 ? region.mLoopStart + region.mLoopLength : length;
    for (unsigned int i = 0; i < frames; i++) {
        size_t at = (size_t)voice.mPosition;
        if (at >= end) {
            if (region.mLoopLength == 0) {
                voice.mState = Voice::kFree;
                return;
            }
            voice.mPosition -= (double)((at - region.mLoopStart) / region.mLoopLength * region.mLoopLength);
            at = (size_t)voice.mPosition;
        }
        size_t next = at + 1 < end ? at + 1 : region.mLoopLength > 0 ? region.mLoopStart : at;
        float part = (float)(voice.mPosition - at);
        float value = (values[at] + (values[next] - values[at]) * part) / 32768.0f;
        voice.mLast[0] += steps[0];
        voice.mLast[1] += steps[1];
        to[i * 2] += value * voice.mLast[0];
        to[i * 2 + 1] += value * voice.mLast[1];
        voice.mPosition += step;
    }
    voice.mLast[0] = gains[0];
    voice.mLast[1] = gains[1];
    if (isLast)
        voice.mState = Voice::kFree;
}

void Synthesizer::MixBlock(float *to, unsigned int frames)
{
    float block[2 * 64] = {};
    for (Voice &voice : mVoices) {
        if (voice.mState != Voice::kFree)
            MixVoice(voice, block, frames);
    }
    if (mHasReverb)
        mReverb.Process(block, frames);
    for (unsigned int i = 0; i < frames * 2; i++)
        to[i] += block[i] * mVolume;
}

void Synthesizer::Mix(float *to, unsigned int frames)
{
    while (frames > 0) {
        unsigned int now = std::min(frames, 64u);
        MixBlock(to, now);
        to += now * 2;
        frames -= now;
    }
}
