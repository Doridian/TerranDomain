// EEWonNet: the game's end of WON's lobby, DAT_00919850 (from RTTI). It isn't decompiled yet: this is only what others
// need of it.
#ifndef EE_EEWONNET_H
#define EE_EEWONNET_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIListBox.h"
#include "../lle/UWideString.h"
#include "EEUICWonNetGamesBox.h"
#include "EEUICWonNetRoomsBox.h"
#include "WONAPI.h"

#include <list>

class UITextLabel;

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

    // what the forms of the lobby call (EEUIEWonNetEvents.cpp)
    void FUN_004c5b24();                        // the form of the rooms opens
    void FUN_004c60b0(const std::wstring &name, WONAPI::Class_006aca30 address);        // connects to a server
    void FUN_004c6e58(const char *name, const char *password);      // makes a game; NULL: without a password
    // makes an account
    void FUN_004c7a9b(const UWideString &name, const UWideString &password, const UWideString &unknown20,
                      const UWideString &mail, bool unknown30);
    void FUN_004c8091(const char *name, const char *password);      // joins a game
    void FUN_004c881c(const char *name, const char *password);      // goes to a room
    void FUN_004c8ccf();                        // shows the games
    void FUN_004c8f0a(UIListBox<UWideString> *list);                // asks who is there, for the list
    void FUN_004ca123(const UWideString &password, const UWideString &mail, bool unknown1c);    // changes the account
    void FUN_004ca2e5();                        // the form for that opens
    void FUN_004cab2a(const UWideString &text); // says something
    void FUN_004cb21a(EEUICWonNetRoomsBox *rooms, UITextLabel *label, UITextLabel *players);    // shows the rooms

    unsigned char mUnknown4[0x24];
    WONAPI::AuthContext *GetAuthContext() const { return mAuthContext; }    // (our name)
    WONAPI::AuthContext *mAuthContext;          // 28 who is signed in
    std::list<WONAPI::SmartPtr<WONAPI::DirEntity> > mServers;       // 2c to choose from (our name)
    unsigned char mUnknown38[0x3c];
    std::wstring mUnknown74;                    // 74 the room's name
    unsigned char mUnknown84[0xfc];
    U16 mUnknown180;                            // 180 the room, or ffff
    unsigned char mUnknown182[4];
    bool mUnknown186;                           // 186 this machine is behind a firewall, for the host
    unsigned char mUnknown187[5];
    bool mUnknown18c;                           // 18c the rooms have changed
    unsigned char mUnknown18d[3];
};

ASSERT_SIZE(EEWonNet, 0x190);

// The lobby on the screen, WON's code with the game's additions ("WONAPI\WONLobby\GameCode\EmpireEarth")
bool FUN_0067f2a5(bool isStarted);              // whether to play in the lobby; always, when it hasn't started
void FUN_0067c6a0(bool hasJoined);              // how joining a game went
const UWideString &FUN_0067d702(NEProtocol *protocol, U32 adapter);     // this machine's address, as others see it

#endif
