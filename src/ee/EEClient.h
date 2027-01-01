// EEClient: the game's end of the lockstep on a machine that joined, "Communications\EEClient.cpp" (docs/NETWORK.md).
#ifndef EE_EECLIENT_H
#define EE_EECLIENT_H

#include "../common/StaticAssert.h"
#include "../lle/NESynchronousClient.h"

const S32 kNumSelectionSerials = 16;        // by the player's number, 0 is the world

// What the host answers a player who wants to join, or tells one who is in the lobby: the errors of
// NEMClientConnectionRequestResponse (our names)
enum EEJoinAnswer {
    kJoinReady = 0,                     // all settings have been sent
    kJoinAccepted = 1,
    kJoinNameTaken = 2,
    kJoinNoPlace = 3,                   // or not a player of the saved game
    kJoinOtherVersion = 4,
    kJoinThrownOut = 5,
    kJoinLeft = 6,                      // the player's own wish
    kJoinGameClosed = 7,                // the host has left
    kJoinOtherFiles = 8,                // another checksum
    kJoinUnknown9 = 9,                  // nothing sends it: docs/BUGS.md, "0x2751"
    kJoinHasStarted = 0x2751            // a string's number; the client knows nothing about it
};

class EEPlayerOptions;

class EEClient : public NESynchronousClient {
public:
    EEClient();
    virtual ~EEClient();                                                        // 004afe52

    // somebody is out of the game (its name is the engine's)
    virtual void DrawDebugInfo(unsigned char slot, U32, bool isOutOfSync, bool isExiting);     // 004b02fc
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
#ifdef PORT
    virtual void AnswerAgain(NEMessage *message);
#endif

    unsigned char GetSelectionSerial(unsigned char player) const { return mSelectionSerials[player]; }
    void SetSelectionSerial(unsigned char player, unsigned char serial) { mSelectionSerials[player] = serial; }

    void FUN_004afe78(U32 player, const EEPlayerOptions &options);    // his settings are others now
    void FUN_004b0cbe(NEMessage *message);  // an input that comes before the game runs
    void FUN_004b0fe7();                    // forgets the serials

    TSCriticalSection *mFastSelectionLock;  // the original's name, in a condition that ESVerify gets
    bool mUnknowne0;                        // e0 no new host is looked for: this player is out, or leaves
    unsigned char mUISlotNumber;            // e1 his place in the lobby's list, 0xff before he has one
    unsigned char mSelectionSerials[kNumSelectionSerials];  // of each player's last selection that was executed
    unsigned char mUnknownf2;               // f2 cleared with them, and never used
    unsigned char mOwnSelectionSerial;      // f3 of the last one sent
    bool mUnknownf4;                        // f4 while the predicted selection is changed
    bool mField_f5;                         // f5 a new host is looked for; cleared as a game restarts
    bool mUnknownf6;                        // f6 one is to be looked for if this one goes: always
    bool mUnknownf7;                        // f7 the server has nothing more to say to this player
    bool mUnknownf8;                        // f8 the host is gone, and no new one is looked for: nothing reads it
    bool mHasLoaded;                        // f9 this machine has loaded the game and waits for the others (our name)
    bool mUnknownfa;                        // fa the host has left the game before it started
    bool mUnknownfb;                        // fb this player was thrown out
#ifdef PORT
    std::atomic<U32> mSaved { 0xffffffff };     // the id of the last order to save that was carried out
#endif
};

ASSERT_SIZE(EEClient, 0xfc);

void FUN_004c36ce(U32 &);               // this machine's player leaves the game. For a message box, with a cast
typedef void (*MessageBoxCallback)(UPTR);    // what EEUIManager takes (our name)

#endif
