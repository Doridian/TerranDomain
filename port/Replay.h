// What plays a recorded game in place of the player and the clock (docs/REPLAY.md, "Natively"). src/ee asks it, in the
// port only, where the hook DLL puts itself between the original's functions (config/ee/probes.tsv).
#ifndef PORT_REPLAY_H
#define PORT_REPLAY_H

#include "../src/common/Types.h"

class EEPhysics;

class Replay {
public:
    virtual ~Replay() {}
    virtual void Start() = 0;                       // in place of the command line's switches: starts the game
    virtual void Tick(EEPhysics &physics) = 0;      // in place of the physics thread's tick
    virtual void Take(EEPhysics &physics) = 0;      // in place of taking the next communications tick from the queue
    virtual bool IsDrawn() const = 0;
};

extern bool gWasRefused;                            // by the host, who has another version, for one
extern bool gHasLobbyStarted;                       // the players are agreed on already (silent/Lobby.cpp)
extern Replay *gReplay;                             // NULL: somebody plays

struct ReplayArguments {
    const char *mRecording;                         // as tools/replay.py writes it
    const char *mHashes;                            // the file for a line a tick
    U32 mTicks;                                     // the process ends after them
    U32 mFirstDumped;                               // all fields after these ticks, too
    U32 mLastDumped;
    const char *mDump;                              // or NULL
    void (*mAfterTick)(U32 tick);                   // or NULL; with it, all is drawn
    // a game of several copies, over the network
    U32 mPeople;                                    // hosted here, for so many; else 0
    const char *mGo;                                // or NULL; the scenario or saved game goes to the others first, and
                                                    // the game starts once there is a file of this name
    U32 mNumber;                                    // or the player that this copy is, from 1, in the game at mAddress
    const char *mAddress;
    U32 mRandomSeed;                                // with orders at random for this copy's player,
    U32 mRandomEvery;                               // every so many ticks; 0: none
};

// false, with the reason on stderr, if the recording can't be read
bool ReplayOpen(const ReplayArguments &arguments);

#endif
