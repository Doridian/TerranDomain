// EEMusicManager: the thread that plays the music. Every five to seven minutes it
// takes another piece that fits the player's epoch, and how loud the battle is
// (DirectMusic's groove level) follows what the camera sees. "Empire Earth\Empire
// Earth\EEMusicManager.cpp"; the events' and the thread's names are the original's,
// from its conditions.
#ifndef EE_EEMUSICMANAGER_H
#define EE_EEMUSICMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/URandom.h"

class EEMusicObject;
class SEConductor;
class TSEvent;
class TSThread;
class UString;

// (our names)
enum {
    kMusicStopped = 0,
    kMusicPaused = 1,
    kMusicPlaying = 2
};

class EEMusicManager {
public:
    EEMusicManager(SEConductor *conductor, S32 inThreadPriority);   // waits until the thread has begun
    virtual ~EEMusicManager();                  // and for its end

    // These tell the thread
    void FUN_0052721c();                        // mPause (nothing calls it)
    void FUN_0052723c(U32 mood);                // mSetIntensity: more at once, less only after a while
    void FUN_005272b5();                        // mStart
    void FUN_00527466();                        // mStop
    U32 GetMood() const { return mMood; }       // (our name)

private:
    static U32 MusicManagerMain(void *inThisPointer);
    static void FUN_005273fd(SEConductor *conductor);   // makes it louder until it's as loud as the option says
    static void FUN_0052765e(SEConductor *conductor);   // makes it quieter until nothing is heard

    void FUN_00527225();                        // pauses
    void FUN_0052726c();                        // takes over the mood
    void FUN_005272be();                        // starts, or goes on
    void FUN_0052746f();                        // stops, and lets go of the piece
    void FUN_005274a4();                        // the next piece
    void FUN_005276c5(U32 milliseconds);        // so much time has gone by


    URandomIntegers mRandom;                    // 4
    SEConductor *mConductor;                    // 14 (this and the rest: our names)
    TSThread *mThread;                          // 18
    TSEvent *mThreadCreated;                    // 1c
    TSEvent *mThreadDone;                       // 20
    TSEvent *mExit;                             // 24
    TSEvent *mPause;                            // 28
    TSEvent *mSetIntensity;                     // 2c
    TSEvent *mStart;                            // 30
    TSEvent *mStop;                             // 34
    EEMusicObject *mPiece;                      // 38
    S32 mScore;                                 // 3c its id
    U32 mState;                                 // 40
    U32 mUntilCalm;                             // 44 milliseconds until the mood may fall
    U32 mMood;                                  // 48 what is played: 1 peace to 3 battle
    volatile U32 mUntilNext;                        // 4c milliseconds until the next piece
    U32 mNextMood;                              // 50

    static UString DAT_009133c8;                // the thread's name
    static float DAT_009133dc;                  // how much louder in a second
    static U32 DAT_009133d8;                    // and how long a step takes, in milliseconds
};

ASSERT_SIZE(EEMusicManager, 0x54);

#endif
