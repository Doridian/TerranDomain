// Class_0042f30a: gArtificialIntelligence: gives the computer players their
// turns, one at a time. Its own name isn't known.
#ifndef EE_CLASS_0042F30A_H
#define EE_CLASS_0042F30A_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class EEComputerPlayer;

class Class_0042f30a {
public:
    void FUN_0042f30a();                // for a new game: finds its computer players
    void FUN_0042f395();                // a tick

    U32 mUnknown0;                              // 0    neither of these uses it
    std::vector<EEComputerPlayer *> mPlayers;   // 4
    U32 mInterval;                              // 14   ms between two turns: each player has one in a second
    U32 mNextTime;                              // 18
    U32 mNext;                                  // 1c
};

ASSERT_SIZE(Class_0042f30a, 0x20);

extern Class_0042f30a *gArtificialIntelligence;

#endif
