// EEWonNet: the game's end of WON's lobby, DAT_00919850 (from RTTI). It isn't decompiled yet: this is only what others
// need of it.
#ifndef EE_EEWONNET_H
#define EE_EEWONNET_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

// What the lobby tells of a game: 004c7e69 writes it, 004c7f8d reads it (docs/NETWORK.md). Our names, by what 004c6b0c
// puts in
struct Class_004c2fc1 {
    UWideString mName;                          // the group's, so the game's
    UWideString mAddress;                       // 14 of the host, from its network plug-in
    UWideString mPassword;                      // 28 empty: none
    U32 mHumanCount;                            // 3c
    U32 mPlaceCount;                            // 40 for humans, with those that are open
    U32 mHostID;                                // 44 WON's number for the host
    U32 mIsOpen : 1;                            // 48 not yet started
    U32 mIsBehindFirewall : 1;                  // the host
    U16 mRoom;                                  // 4c the group of the room it was made in
};

ASSERT_SIZE(Class_004c2fc1, 0x50);

class NEProtocol;

class EEWonNet {
public:
    EEWonNet();                                 // 004c55df
    virtual ~EEWonNet();                        // 004c5924

    bool FUN_00410707();                        // whether there is a CD key (EEUIEMultiplayerEvents.cpp)
    void FUN_004c676d(const UWideString &name);         // has the password of an account sent by mail
    void FUN_004c91a3(const char *name, const char *password);      // signs in
    void FUN_004c9e16();                        // makes sure that the game is the newest, before signing in
    void FUN_004ca0f5();                        // lets go of the two sounds it plays
    bool FUN_004c86a0(S32);
    void FUN_004c9df8(Class_004c2fc1 &game);    // gives what it tells
    void FUN_004ca0fa();
    void FUN_004cb163(const Class_004c2fc1 &game);      // tells something else
    void FUN_004ca0ff(U32);                     // these two for messages 433 and 434 of the window
    void FUN_004ca114();
    void FUN_005248d4();                        // does nothing

    unsigned char mUnknown4[0x182];
    bool mUnknown186;                           // 186 this machine is behind a firewall, for the host
    unsigned char mUnknown187[9];
};

ASSERT_SIZE(EEWonNet, 0x190);

// The lobby on the screen, WON's code with the game's additions ("WONAPI\WONLobby\GameCode\EmpireEarth")
bool FUN_0067f2a5(bool isStarted);              // whether to play in the lobby; always, when it hasn't started
void FUN_0067c6a0(bool hasJoined);              // how joining a game went
const UWideString &FUN_0067d702(NEProtocol *protocol, U32 adapter);     // this machine's address, as others see it

#endif
