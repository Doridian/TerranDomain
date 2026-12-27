// EEServer: the game's end of the lockstep on the machine that hosts. It isn't
// decompiled yet: this is only what others need of it.
#ifndef EE_EESERVER_H
#define EE_EESERVER_H

#include "../common/StaticAssert.h"
#include "../lle/NESynchronousServer.h"
#include "EEClient.h"

class EEPlayerOptions;

class EEServer : public NESynchronousServer {
public:
    // the second is lle's last, which it doesn't use
    EEServer(UWideString &name, U32, U32 currentCT, U32 currentPhysicsTick, bool publish, bool);
    virtual ~EEServer();                                                                // 004c2691

    // by their addresses, as nothing here is decompiled yet
    virtual void DrawDebugInfo(unsigned char slot, U32, bool, bool);                    // 004c34ad
    virtual bool IsClient() { return false; }                                           // 004b129f
    virtual bool IsServer() { return true; }                                            // 004b129c
    virtual void BootPlayer(unsigned char slot, bool wasBooted, bool);                  // 004c2ff7
    virtual bool IsWaiting();                                                           // 004c3703
    virtual bool IsLoading();                                                           // 004c3727
    virtual void BeforePause() {}                                                       // 005248d4
    virtual void OnReconnectTimeout();                                                  // 004c45bd
    virtual void OnXferStatus(unsigned char &slot, unsigned char &percentDone, U32 &xferID,
                              unsigned char &status);                                   // 004c4a5a
    virtual void Unknown17(U32);                                                        // 004c3eb3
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

    void FUN_004c3407(const EEPlayerOptions &player);   // removes the one who had his place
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
