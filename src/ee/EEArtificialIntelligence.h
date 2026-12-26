// EEArtificialIntelligence: gives the computer players their turns, one at a time.
// One object, gArtificialIntelligence. docs/COMPUTERPLAYER.md.
#ifndef EE_EEARTIFICIALINTELLIGENCE_H
#define EE_EEARTIFICIALINTELLIGENCE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class EEComputerPlayer;

class EEArtificialIntelligence {
public:
    EEArtificialIntelligence() : mNextTime(0), mNext(0) { mInterval = 1000; }
    virtual ~EEArtificialIntelligence() {}

    void FUN_0042f30a();                        // for a new game: finds its computer players
    void FUN_0042f395();                        // a tick

    std::vector<EEComputerPlayer *> mPlayers;   // 4
    U32 mInterval;                              // 14   ms between two turns: each player has one in a second
    U32 mNextTime;                              // 18
    U32 mNext;                                  // 1c
};

ASSERT_SIZE(EEArtificialIntelligence, 0x20);

#endif
