// RTSPhysics: the thread that plays the game's ticks, and its random numbers.
// It isn't decompiled yet: this is only what others need of it.
#ifndef EE_RTSPHYSICS_H
#define EE_RTSPHYSICS_H

#include "../common/Types.h"
#include "../lle/URandom.h"

class EEComplexUnit;
class NEMessage;
class TSThread;

class RTSPhysics {
public:
    void FUN_00545c8f();                            // ends the players' turns
    S32 FUN_005531c2(S32 first, S32 last);          // a random number, both included
    float FUN_005531a8(float least, float most);    // a random number
    U32 GetTime() const { return mTime; }
    // 0 if a unit isn't about to become another, 1 if it is and 3 if it's the
    // new one; one more when the other is of another player
    S32 FUN_00546478(EEComplexUnit *unit);
    void FUN_00546f57(NEMessage *message);          // loads a game, in its own time (EEPhysics')
    float GetUnknown8c() const { return mUnknown8c; }

    float GetTickTime() const { return mTickTime; } // (our name)

    unsigned char mUnknown0[0x18];
    URandom mRandom;                                // 18
    unsigned char mUnknown28[0xc];
    TSThread *mThread;
    unsigned char mUnknown38[0x4c];
    float mField_84;                                // time of the vote, EEPhysics'
    unsigned char mUnknown88[4];
    float mUnknown8c;                               // how much time a tick is, for what moves
    unsigned char mUnknown90[8];
    float mTickTime;                                // 98 what a tick takes
    unsigned char mUnknown9c[8];
    U32 mTickMilliseconds;                          // a4 ms since the last tick, 0 at first
    unsigned char mUnknowna8[0x28];
    U32 mTime;                                      // d0 of the game, in ms
};

#endif
