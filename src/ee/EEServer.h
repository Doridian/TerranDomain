// EEServer: the game's end of the lockstep on the machine that hosts (docs/NETWORK.md).
#ifndef EE_EESERVER_H
#define EE_EESERVER_H

#include "../common/StaticAssert.h"
#include "../lle/NESynchronousServer.h"
#include "EEClient.h"

#include <map>

class EEPlayerOptions;

// What a multiplayer game's start waits for (our names)
enum EELoadingState {
    kLoadingDone = 0,
    kLoadingGame = 1,                       // for EEMStartLoadingResponse of all
    kLoadingMainScreen = 2                  // for EEMLoadMainScreenResponse of all
};

class EEServer : public NESynchronousServer {
public:
    // the second is lle's last, which it doesn't use
    EEServer(UNCHANGED UWideString &name, U32, U32 currentCT, U32 currentPhysicsTick, bool publish, bool);     // 004c2536
    virtual ~EEServer();                                                                // 004c2691

    // somebody is out of the game (its name is the engine's)
    virtual void DrawDebugInfo(unsigned char slot, U32 wasRemoved, bool isOutOfSync, bool isExiting);    // 004c34ad
    virtual bool IsClient() { return false; }                                           // 004b129f
    virtual bool IsServer() { return true; }                                            // 004b129c
    virtual void BootPlayer(unsigned char slot, bool wasBooted, bool isExiting);        // 004c2ff7
    virtual bool IsWaiting();                                                           // 004c3703
    virtual bool IsLoading();                                                           // 004c3727
    virtual void BeforePause() {}                                                       // 005248d4
    virtual void OnReconnectTimeout();                                                  // 004c45bd
    virtual void OnXferStatus(unsigned char &slot, unsigned char &percentDone, U32 &xferID,
                              unsigned char &status);                                   // 004c4a5a
    virtual void Unknown17(U32 sound);                                                  // 004c3eb3
    virtual void Unknown18();                                                           // 004c52fe
    virtual unsigned char GetFirstFreePlayer();                                         // 004c36d9
    virtual bool Unknown20();                                                           // 004c5327
    virtual UWideString *GetPlayerName(unsigned char player);                           // 004c372e
    virtual unsigned char GetPlayerSlot(unsigned char player);                          // 004c379b
    virtual bool AcceptInput(NEMessage *message);                                       // 004c3b92
    virtual void BeforeInput(NEMessage *message);                                       // 004c3d90
    virtual bool IsPlayerThere(unsigned char player);                                   // 004c3e96
    virtual void OnLaggers(std::vector<unsigned char> &slots, bool isSerious);          // 004c470e
    virtual void HandleMessage(NEMessage *message);                                     // 004c3839

    unsigned char GetSelectionSerial(unsigned char player) const { return mSelectionSerials[player]; }
    void SetSelectionSerial(unsigned char player, unsigned char serial) { mSelectionSerials[player] = serial; }

    // somebody wants to join: answers him, and tells everyone if he may
    void FUN_004c26ff(unsigned char slot, EEPlayerOptions &options, const UWideString &version, U32 checksum);
    void FUN_004c3407(const EEPlayerOptions &player);   // removes the one who had his place
    unsigned char FUN_004c37c4(unsigned char place);    // the slot of the player who has it, 0xff for nobody
    unsigned char FUN_004c37f7(unsigned char slot);     // and the other way; 0 for nobody
    void FUN_004c3f1a(NEMessage *message);              // an input that comes before the game runs
    bool FUN_004c4503(unsigned short edict);            // a vote begins; who hasn't voted in the last one did for it
    void FUN_004c459a();                                // forgets the selections' serials
    void FUN_004c483a();                                // tells all who has which slot
    void FUN_004c4adb(unsigned char slot, unsigned char vote, unsigned char weight);    // and ends it with the last
    void FUN_004c4be4(unsigned char place, const EEPlayerOptions &player);      // tells all his settings
    void FUN_004c4c7c(unsigned char place, float ping);                         // and this one

    // the original's names, in conditions that ESVerify gets
    TSCriticalSection *mAttemptToRemovePlayerLock;
    TSCriticalSection *mSearchForSlotLock;
    TSCriticalSection *mFastSelectionLock;
    std::map<unsigned char, unsigned char> mSlotsByPlace;       // 214 the slot of who has a place in the lobby
    std::map<unsigned char, bool> mAreBehindFirewall;                    // 220 by slot
    unsigned char mHasVoted[256];           // 22c by slot
    unsigned short mEdict;                  // 32c what is voted on, 0 for nothing
    unsigned short mVotesFor;               // 32e
    unsigned short mVotesAgainst;           // 330
    unsigned short mLaggerBits;             // 332 bits by the player's number, of the last EEMLagStatus
    unsigned char mVoteCount;               // 334
    unsigned char mNumStartLoadingResponses;
    unsigned char mLoadingState;            // EELoadingState
    unsigned char mNumPlayersGone;          // not waited for any more
    unsigned char mSelectionSerials[kNumSelectionSerials];  // as EEClient's
    unsigned char mUnknown348;              // cleared with them, and never used
    unsigned char mOwnSelectionSerial;
    bool mUnknown34a;                       // while the predicted selection is changed
    bool mField_34b;                        // this server continues another's game; cleared as it restarts
    bool mUnknown34c;                       // this machine's player is out
};

ASSERT_SIZE(EEServer, 0x350);

#endif
