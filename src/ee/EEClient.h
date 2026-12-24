// EEClient: the game's end of the lockstep on a machine that joined. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EECLIENT_H
#define EE_EECLIENT_H

#include "../common/StaticAssert.h"
#include "../lle/NESynchronousClient.h"

const S32 kNumSelectionSerials = 17;        // by the player's number, 0 is the world

class EEClient : public NESynchronousClient {
public:
    EEClient();
    virtual ~EEClient();

    unsigned char GetSelectionSerial(unsigned char player) const { return mSelectionSerials[player]; }
    void SetSelectionSerial(unsigned char player, unsigned char serial) { mSelectionSerials[player] = serial; }

    TSCriticalSection *mFastSelectionLock;  // the original's name, in a condition that ESVerify gets
    unsigned char mUnknowne0[2];
    unsigned char mSelectionSerials[kNumSelectionSerials];  // of each player's last selection that was executed
    unsigned char mOwnSelectionSerial;      // of the last one sent
    unsigned char mUnknownf4;
    bool mField_f5;                         // cleared as a game restarts
    unsigned char mUnknownf6[6];
};

ASSERT_SIZE(EEClient, 0xfc);

#endif
