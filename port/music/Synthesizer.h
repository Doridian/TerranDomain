// Plays an instrument's notes, as Microsoft's software synthesizer does for DirectMusic. Its rules are DLS level 1's;
// levels and reverb were measured (docs/PORT.md).
#ifndef TD_MUSIC_SYNTHESIZER_H
#define TD_MUSIC_SYNTHESIZER_H

#include <vector>

#include "Instruments.h"

enum { kMusicRate = 44100, kMusicChannels = 16 };

class Reverb {
public:
    Reverb();
    void Set(float gain, float mix, float seconds, float highRatio);        // the first two in decibels
    void Clear();
    void Process(float *values, unsigned int frames);       // left and right after each other

private:
    enum { kLines = 8 };

    std::vector<float> mLines[kLines];
    unsigned int mAt[kLines];
    float mFeedback[kLines], mDamping[kLines], mLast[kLines];
    float mDry, mWet;
};

class Synthesizer {
public:
    Synthesizer();

    void SetInstrument(unsigned int channel, const InstrumentFile *file, const Instrument *instrument);
    void SetController(unsigned int channel, unsigned int controller, float value);     // 0 to 127
    void SetPitchBend(unsigned int channel, float value);                               // 0 to 16383, 8192 for none
    void SetVolume(float gain) { mVolume = gain; }
    void SetReverb(bool isOn) { mHasReverb = isOn; }
    Reverb &GetReverb() { return mReverb; }

    void StartNote(unsigned int channel, int key, int velocity, unsigned int id);
    void EndNote(unsigned int id);
    void EndAllNotes();             // they fade as each does at its end
    void Silence();

    void Mix(float *to, unsigned int frames);           // adds to what's there

private:
    enum { kVoices = 64 };          // DirectMusic's has 32, and leaves out notes then

    struct Channel {
        const InstrumentFile *mFile;
        const Instrument *mInstrument;
        float mVolume, mExpression, mPan, mWheel, mBend;
    };

    struct Voice {
        enum State { kFree, kAttack, kDecay, kRelease, kStop };

        State mState;
        unsigned int mId;
        unsigned int mChannel;
        int mKey;
        unsigned int mAge;
        const Region *mRegion;
        const Sample *mSample;
        double mPosition;
        double mStep;               // the sample's frames in one of ours
        float mGain;                // region's and velocity's
        float mAttackStep;          // in a frame: of 0 to 1
        float mDecayStep, mReleaseStep;         // in a frame: decibels
        float mAttack;              // 0 to 1 while it rises
        float mLevel;               // in decibels below the top
        float mSustain;
        double mVibrato;
        double mVibratoStep;
        unsigned int mVibratoWait;
        float mLast[2];             // the gains at the end of the last block
    };

    void MixVoice(Voice &voice, float *to, unsigned int frames);
    void MixBlock(float *to, unsigned int frames);
    Voice &FreeVoice();

    Channel mChannels[kMusicChannels];
    Voice mVoices[kVoices];
    Reverb mReverb;
    float mVolume;
    bool mHasReverb;
    unsigned int mAge;
};

#endif
