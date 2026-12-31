// Plays a piece as DirectMusic does: pattern after pattern, drawn from those for the level of excitement. All its times
// are in ticks from the start of the piece, or of what is played between two.
#ifndef TD_MUSIC_PLAYER_H
#define TD_MUSIC_PLAYER_H

#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "Score.h"
#include "Synthesizer.h"

// A piece with its instruments
struct Piece {
    struct Voice {
        std::shared_ptr<InstrumentFile> mFile;
        const Instrument *mInstrument;          // NULL for one that isn't there
    };

    Score mScore;
    std::vector<Voice> mVoices;                 // for each of the band
};

class PieceLoader {
public:
    void SetFolder(const std::string &folder) { mFolder = folder; }
    std::shared_ptr<Piece> Load(const std::string &name);       // NULL if it can't be read

private:
    std::string mFolder;
    std::map<std::string, std::shared_ptr<InstrumentFile>> mFiles;
};

// What is heard, for who wants to know (port/programs/tunes.cpp)
class PlayerListener {
public:
    virtual ~PlayerListener() {}
    virtual void OnPattern(double at, const Pattern &pattern, int level) = 0;
    virtual void OnNote(double at, unsigned int channel, int key, int velocity, int duration) = 0;
};

class Player {
public:
    explicit Player(unsigned int seed);

    // Each can be called while another thread mixes
    void Play(const std::shared_ptr<Piece> &piece, unsigned int repeats);
    void MoveTo(const std::shared_ptr<Piece> &piece, unsigned int repeats);     // at the next bar line, by a bar between
    void Stop();
    std::shared_ptr<Piece> GetPlaying();
    void SetLevel(int level);                   // added to the pieces'; from the next pattern on
    void SetVolume(float gain);
    void SetReverb(bool isOn);
    void SetReverbStyle(float gain, float mix, float seconds, float highRatio);
    void SetListener(PlayerListener *listener) { mListener = listener; }

    void Mix(float *to, unsigned int frames);   // adds to what's there

private:
    struct Event {
        double mAt;
        unsigned int mChannel;
        const Note *mNote;                      // or
        const Curve *mCurve;
    };
    struct Ending {
        double mAt;
        unsigned int mId;
    };
    struct Moving {
        double mStart, mLength;
        unsigned int mChannel;
        const Curve *mCurve;
    };

    void Start(const std::shared_ptr<Piece> &piece, unsigned int repeats, int length);
    void ApplyBand();
    void NextPattern();
    void Do(const Event &event);
    void DoAllUntilNow();
    void Move();
    int Chance(int range);                      // around 0

    std::mutex mLock;
    std::set<std::shared_ptr<InstrumentFile>> mFiles;       // of all that played: their last notes may still sound
    Synthesizer mSynthesizer;
    PlayerListener *mListener;
    std::minstd_rand mRandom;
    int mLevel;

    std::shared_ptr<Piece> mPiece;              // what plays
    unsigned int mRepeats;
    int mLength;                                // how far it's played before it starts again
    double mNow;
    double mPatternStart, mPatternEnd;
    std::vector<Event> mEvents;                 // of the patterns drawn, by time
    size_t mNextEvent;
    std::vector<Ending> mEndings;               // of notes that sound
    std::vector<Moving> mMoving;                // curves on their way
    unsigned int mNextId;
    int mTranspositions[kMusicChannels];

    std::shared_ptr<Piece> mNext;               // what comes after
    unsigned int mNextRepeats;
    double mNextAt;
    bool mIsBetween;                            // in the bar before it
};

#endif
