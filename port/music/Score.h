// A piece of music as DirectMusic has it: a segment (.sgt) with its style (.sty), as far as Empire Earth's go. Each of
// them has one tempo, one chord, one command and one band, all at its start, and a style with patterns for four levels
// of excitement (groove levels).
#ifndef TD_MUSIC_SCORE_H
#define TD_MUSIC_SCORE_H

#include <string>
#include <vector>

enum { kTicksPerQuarter = 768 };

// A chord, for the notes that are written as steps in one
struct Chord {
    unsigned int mNotes;            // a bit for each half tone above the root
    unsigned int mScale;            // the same, above the scale's root
    int mRoot;
    int mScaleRoot;

    int KeyOf(unsigned int value, unsigned int playMode) const;         // MIDI's, outside of 0 to 127 for none
};

struct Note {
    int mAt;                        // in ticks from the pattern's start, which may be a little before it
    int mDuration;
    unsigned int mVariations;       // a bit for each that has it
    unsigned int mValue;
    unsigned char mPlayMode;
    unsigned char mVelocity;
    unsigned char mTimeRange, mDurationRange, mVelocityRange;       // how much of each is up to chance
};

// A controller, or the bend of the pitch, that moves from one value to another
struct Curve {
    enum { kPitchBend = 3, kController = 4 };           // and two kinds of aftertouch, which the instruments don't use
    enum { kLinear = 0, kInstant = 1, kExponential = 2, kLogarithmic = 3, kSine = 4 };

    int mAt;
    int mDuration;
    unsigned int mVariations;
    short mFrom, mTo;
    unsigned char mType, mShape, mController;

    float ValueAt(float part) const;                    // part: 0 to 1
};

struct Part {
    unsigned int mVariations;                           // those that there are, a bit for each
    int mLength;
    std::vector<Note> mNotes;                           // both sorted by time
    std::vector<Curve> mCurves;
};

struct Pattern {
    struct Use {
        unsigned int mPart;
        unsigned int mChannel;
    };

    std::string mName;
    int mLowest, mHighest;          // the levels that it's for
    int mEmbellishment;             // 0 for the music itself, else bits: a fill, break, intro or end
    int mLength;
    std::vector<Use> mUses;
};

struct BandEntry {
    enum { kHasPatch = 0x01, kHasPan = 0x20, kHasVolume = 0x40, kHasTransposition = 0x80 };

    unsigned int mChannel;
    unsigned int mPatch;
    unsigned int mFlags;
    int mPan, mVolume, mTransposition;
    std::string mFile;              // with the instrument; none for one of General MIDI's
};

struct Score {
    int mLength;                    // in ticks
    int mMeasure;
    double mTempo;                  // quarters a minute
    int mLevel;                     // to which the game's is added
    Chord mChord;
    std::vector<BandEntry> mBand;
    std::vector<Part> mParts;
    std::vector<Pattern> mPatterns;

    // FOLDER with a separator at its end; false for files that aren't there or no such piece
    bool Read(const std::string &folder, const std::string &name);
};

bool ReadWholeFile(const std::string &path, std::vector<unsigned char> &data);

#endif
