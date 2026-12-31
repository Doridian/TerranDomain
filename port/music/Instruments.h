// The instruments of a DLS file (Downloadable Sounds, level 1), or of a SoundFont (version 2).
#ifndef TD_MUSIC_INSTRUMENTS_H
#define TD_MUSIC_INSTRUMENTS_H

#include <fstream>
#include <string>
#include <vector>

struct Sample {
    unsigned int mRate;
    std::vector<short> mValues;     // one channel
};

// How an instrument sounds over time. Times are in timecents (1200 to a factor of 2, 0 for a second), pitches in cents
struct Articulation {
    static const int kNoTime = -0x7fff;

    float mAttack, mDecay, mRelease;
    float mSustain;                 // 0 to 1, of the 96 decibels
    float mAttackByVelocity, mDecayByKey;
    float mVibratoRate, mVibratoDelay;      // the first in cents above 8.176 Hz
    float mVibratoPitch, mVibratoPitchByWheel;
    float mVibratoVolume;           // in decibels

    Articulation();
};

struct Region {
    int mLowest, mHighest;          // keys
    int mLowestVelocity, mHighestVelocity;
    int mGroup;                     // of drums that stop each other, 0 for none
    bool mIsOverlapping;            // or the same key stops itself
    unsigned int mSample;
    float mKey;                     // the sample's own, with cents
    float mGain;
    unsigned int mLoopStart, mLoopLength;       // 0 for none
    Articulation mArticulation;
};

struct Instrument {
    unsigned int mPatch;            // drums: the highest bit; the bank's two parts and the program: 7 bits in a byte each
    std::vector<Region> mRegions;

    const Region *Find(int key, int velocity) const;
};

class InstrumentFile {
public:
    bool Read(const std::string &path);
    bool Read(const std::vector<unsigned char> &data);
    // General MIDI's instruments, which aren't the game's (GeneralMidi.cpp): only those of these patches
    void ReadGeneral(const std::vector<unsigned int> &patches);
    const Instrument *Find(unsigned int patch) const;
    const Sample &GetSample(unsigned int index) const { return mSamples[index]; }

private:
    bool ReadSoundFont(std::ifstream &file, const std::vector<unsigned int> &patches);

    std::vector<Instrument> mInstruments;
    std::vector<Sample> mSamples;
};

#endif
