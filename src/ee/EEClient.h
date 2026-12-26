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
    virtual ~EEClient();                                                        // 004afe36

    // by their addresses, as nothing here is decompiled yet
    virtual void DrawDebugInfo(unsigned char slot, U32, bool, bool);            // 004b02fc
    virtual bool IsClient() { return true; }                                    // 004b129c
    virtual bool IsServer() { return false; }                                   // 004b129f
    virtual FSFileSpec *OpenIncomingFile(const UWideString &name, U32 fileID);  // 004b0015
    virtual bool IsMigrating();                                                 // 004b056c
    virtual U32 GetConnectArgument();                                           // 004b0573
    virtual unsigned char GetUISlotNumber();                                    // 004b0579
    virtual bool IsSilenceExpected();                                           // 004afeda
    virtual void OnConnect(U32 status);                                         // 004afee1
    virtual void HandleMessage(NEMessage *message);                             // 004b0580
    virtual void BeforeSending(NEMessage *message);                             // 004b0aa3
    virtual void OnServerLost();                                                // 004b0b74
    virtual U32 OnStartGame(U32 offsetStartTime);                               // 004b100a
    virtual void OnStopGame() {}                                                // 005248d4
    virtual void OnSilence(U32 millisecondsLeft);                               // 004b1168

    unsigned char GetSelectionSerial(unsigned char player) const { return mSelectionSerials[player]; }
    void SetSelectionSerial(unsigned char player, unsigned char serial) { mSelectionSerials[player] = serial; }

    void FUN_004b0fe7();                    // forgets the serials

    TSCriticalSection *mFastSelectionLock;  // the original's name, in a condition that ESVerify gets
    bool mUnknowne0;                        // no new host is looked for
    unsigned char mUnknowne1;
    unsigned char mSelectionSerials[kNumSelectionSerials];  // of each player's last selection that was executed
    unsigned char mOwnSelectionSerial;      // of the last one sent
    unsigned char mUnknownf4;
    bool mField_f5;                         // a new host is looked for; cleared as a game restarts
    unsigned char mUnknownf6[4];
    bool mUnknownfa;                        // the host has left the game before it started
    unsigned char mUnknownfb;
};

ASSERT_SIZE(EEClient, 0xfc);

#endif
