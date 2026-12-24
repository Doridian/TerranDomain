// EEServer: the game's end of the lockstep on the machine that hosts. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EESERVER_H
#define EE_EESERVER_H

#include "../common/StaticAssert.h"
#include "../lle/NESynchronousServer.h"
#include "EEClient.h"

class EEServer : public NESynchronousServer {
public:
    virtual ~EEServer();

    unsigned char GetSelectionSerial(unsigned char player) const { return mSelectionSerials[player]; }
    void SetSelectionSerial(unsigned char player, unsigned char serial) { mSelectionSerials[player] = serial; }

    unsigned char FUN_004c37c4(unsigned char slot);     // the player that plays from there
    void FUN_004c483a();                                // tells all who has which slot

    // the original's names, in conditions that ESVerify gets
    TSCriticalSection *mAttemptToRemovePlayerLock;
    TSCriticalSection *mSearchForSlotLock;
    TSCriticalSection *mFastSelectionLock;
    unsigned char mUnknown214[0x120];
    unsigned char mUnknown334;
    unsigned char mNumStartLoadingResponses;
    unsigned char mLoadingState;            // 2 while the main screens load, 0 when all have
    unsigned char mNumPlayersGone;          // not waited for any more
    unsigned char mSelectionSerials[kNumSelectionSerials];  // as EEClient's
    unsigned char mOwnSelectionSerial;
    unsigned char mUnknown34a;
    bool mField_34b;                        // cleared as a game restarts
    unsigned char mUnknown34c[4];
};

ASSERT_SIZE(EEServer, 0x350);

#endif
