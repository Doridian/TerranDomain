// RTSPhysics: the thread that plays the game's ticks, and its random numbers.
// It isn't decompiled yet: this is only what others need of it.
#ifndef EE_RTSPHYSICS_H
#define EE_RTSPHYSICS_H

#include "../common/Types.h"

class NEMessage;
class TSThread;

class RTSPhysics {
public:
    S32 FUN_005531c2(S32 first, S32 last);          // a random number, both included
    void FUN_00546f57(NEMessage *message);          // loads a game, in its own time (EEPhysics')
    float GetUnknown8c() const { return mUnknown8c; }

    unsigned char mUnknown0[0x18];
    U32 mSeed;
    unsigned char mUnknown1c[0x18];
    TSThread *mThread;
    unsigned char mUnknown38[0x4c];
    float mField_84;                                // time of the vote, EEPhysics'
    unsigned char mUnknown88[4];
    float mUnknown8c;                               // how much time a tick is, for what moves
    unsigned char mUnknown90[0x40];
    U32 mTime;                                      // d0 of the game, in ms
};

#endif
