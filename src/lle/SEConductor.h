// SEConductor: plays DirectMusic's segments as the game's music. A mixer has
// one (lle's exports).
#ifndef LLE_SECONDUCTOR_H
#define LLE_SECONDUCTOR_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"
#include "TSScheduler.h"
#include "UWideString.h"

#include <vector>

class SEMixer;
class SEScore;
struct IDirectMusic;
struct IDirectMusicComposer;
struct IDirectMusicLoader;
struct IDirectMusicPerformance;
struct IDirectMusicPort;

// What the conductor does at the moment; the enumerations' names are ours.
enum {
    kSEConductorOff = 0,
    kSEConductorOn = 1
};

// what the game can be told about
enum {
    kSEScoreAborted = 0,
    kSEScoreAlmostEnds = 1,
    kSEScoreEnded = 2,
    kSEScoreStarted = 3,
    kSEMusicStarted = 4,
    kSEMusicStopped = 5,
    kSENotificationCount = 6
};

// how TransitionTo gets from one score to the next
enum {
    kSETransitionGroove = 0,
    kSETransitionFill = 1,
    kSETransitionBreak = 2,
    kSETransitionIntro = 3,
    kSETransitionEnd = 4,
    kSETransitionEndAndIntro = 5
};
enum {
    kSETransitionMeasure = 0,
    kSETransitionModulate = 1,
    kSETransitionLong = 2
};

class LLE_API SEConductor {
public:
    typedef void (*NotificationCallback)(SEConductor &conductor, S32 score);

    U32 GetChannelGroupCount() { return mChannelGroupCount; }
    U32 GetConductorState() const { return mState; }
    S32 GetCurrentlyPlayingScore();             // -1 for none
    U32 GetIntensity() const { return mIntensity; }
    const UWideString &GetMusicFolder() const { return mMusicFolder; }
    U32 GetReverbState() const { return mReverb; }
    SEScore *GetScore(S32 id) const;
    S32 GetScoreID(SEScore *score) const;
    float GetVolume() const { return mVolume; }

    // a file in the music folder; the same one twice gets the same id
    S32 LoadScore(const UWideString &name, S32 &id) { return LoadScore(name, id, false); }
    S32 Play(S32 id);
    S32 Queue(S32 id);                          // after what's playing
    S32 SetChannelGroupCount(U32 count);        // only while it's off
    S32 SetConductorState(U32 state);
    S32 SetIntensity(U32 intensity, bool isForced);     // DirectMusic's groove level
    S32 SetMusicFolder(const UWideString &folder);      // with a backslash at its end
    // they're called on the conductor's thread
    void SetNotificationCallback(U32 notification, NotificationCallback callback)
    {
        mCallbacks[notification] = callback;
    }
    S32 SetReverb(U32 state);                   // 1 for on
    S32 SetReverbStyle(float inGain, float highFrequencyRatio, float mix, float time);
    S32 SetVolume(float volume);                // 0 to 1
    S32 Stop();
    S32 TransitionTo(S32 id, U32 command, U32 when);
    S32 UnloadScore(S32 id);

private:
    friend class SEMixer;
    friend class SEScore;

public:         // for the library's instances (*Instances.cpp)
    // a score that's loaded, or will be once the conductor is on
    struct Entry {
        UWideString mName;
        SEScore *mScore;
        S32 mID;
        U32 mLoadCount;
    };

private:

    SEConductor();
    virtual ~SEConductor();

    static U32 EventHandler(void *conductor);
    IDirectMusicPerformance *GetPerformance() const { return mPerformance; }
    S32 InitializeConductor();
    S32 InitializePorts(IDirectMusicPerformance *performance, IDirectMusic *directMusic, IDirectMusicPort *&port);
    S32 LoadScore(const UWideString &name, S32 &id, bool isReload);
    S32 SetDirectMusicFolder(const UWideString &folder);
    void SetMixer(SEMixer *mixer) { mMixer = mixer; }
    S32 UninitializeConductor();

    std::vector<Entry> mScores;
    UWideString mMusicFolder;
    NotificationCallback mCallbacks[kSENotificationCount];
    TSThread *mEventHandler;
    TSCriticalSection *mLock;
    TSEvent *mNotificationEvent;
    TSEvent *mEventHandlerExit;
    TSEvent *mEventHandlerThreadDone;
    SEMixer *mMixer;
    IDirectMusicPerformance *mPerformance;
    IDirectMusicComposer *mComposer;
    IDirectMusicLoader *mLoader;
    IDirectMusic *mDirectMusic;
    IDirectMusicPort *mPort;
    float mVolume;
    U32 mState;
    U32 mReverb;
    S32 mNextID;
    U32 mIntensity;
    U32 mChannelGroupCount;
};

ASSERT_SIZE(SEConductor, 0x84);

#endif
