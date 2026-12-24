// NERecordPlayback: what the client and the server have received goes through
// it (lle's exports). It hands messages on, writes them to a file as well, or
// hands on a file's in their place at the pace they came in. ee never asks for
// a recording (docs/SIMULATION.md).
#ifndef LLE_NERECORDPLAYBACK_H
#define LLE_NERECORDPLAYBACK_H

#include "NEMessage.h"
#include "TSLocks.h"

class FSFileSpec;
class TSThread;
class UString;

// What it does. knerpmPlaying is the original's name (in a condition that
// ESVerify gets); the others are ours.
enum {
    kRecordPlaybackPassing = 1,
    kRecordPlaybackRecording = 2,
    knerpmPlaying = 3
};

// Where a recording is. There's no code for the second
enum {
    kRecordingInFile = 1,
    kRecordingElsewhere = 2
};

class LLE_API NERecordPlayback {
public:
    typedef void (*Callback)(NEMessage *message, void *argument);

    NERecordPlayback(Callback callback, void *argument);
    ~NERecordPlayback();

    unsigned char GetMode() { return mMode; }
    // these open the file and close it later, and don't delete it
    S32 PassMode();
    S32 RecordMode(FSFileSpec *file);
    S32 RecordMode(UString &, U32 &);
    S32 PlaybackMode(FSFileSpec *file);
    S32 PlaybackMode(UString &, U32 &);

    // takes the caller's reference, but leaks the message while it plays
    void Process(NEMessage *message);

    bool PlaybackComplete();
    // slow: every pause takes 45 times as long
    void SetSlowPlayback() { mPlaybackThreadSlowModeToggleEvent->Set(); }
    void SetNormalPlayback() { mPlaybackThreadNormalModeToggleEvent->Set(); }

private:
    static U32 PlaybackThreadFunction(void *argument);
    void SwitchModes(unsigned char mode);

    Callback mCallbackFunction;
    TSThread *mPlaybackThread;
    TSEvent *mPlaybackThreadQuitEvent;
    TSEvent *mPlaybackThreadExiting;
    TSEvent *mPlaybackThreadSlowModeToggleEvent;
    TSEvent *mPlaybackThreadNormalModeToggleEvent;
    FSFileSpec *mRecordFile;
    FSFileSpec *mPlaybackFile;
    void *mCallbackArgument;
    U32 mRecordingStart;        // the file's first four bytes
    unsigned char mMode;
    unsigned char mRecordMode;
    unsigned char mPlaybackMode;
};

ASSERT_SIZE(NERecordPlayback, 0x2c);

#endif
