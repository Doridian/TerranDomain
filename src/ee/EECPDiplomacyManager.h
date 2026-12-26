// EECPDiplomacyManager: nothing: it has a player and an empty update.
#ifndef EE_EECPDIPLOMACYMANAGER_H
#define EE_EECPDIPLOMACYMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEComputerPlayer;

class EECPDiplomacyManager {
public:
    EECPDiplomacyManager(EEComputerPlayer *player);
    virtual ~EECPDiplomacyManager();

    void FUN_006048ab(U32 time);        // would be its update

    EEComputerPlayer *mPlayer;          // 4
};

ASSERT_SIZE(EECPDiplomacyManager, 0x8);

#endif
