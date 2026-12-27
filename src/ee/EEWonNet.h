// EEWonNet: the game's end of WON's lobby, DAT_00919850 (from RTTI). It isn't decompiled yet: this is only what others
// need of it.
#ifndef EE_EEWONNET_H
#define EE_EEWONNET_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

// What the lobby tells of the game here
struct Class_004c2fc1 {
    UWideString mUnknown0;
    UWideString mUnknown14;
    UWideString mUnknown28;
    U32 mHumanCount;                            // 3c (this and the next: our names)
    U32 mPlaceCount;                            // 40 for humans, with those that are open
    U32 mUnknown44;
    U32 mIsOpen : 1;                            // 48 (our name)
    U32 mUnknown4c;
};

ASSERT_SIZE(Class_004c2fc1, 0x50);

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

    unsigned char mUnknown4[0x182];
    bool mUnknown186;                           // 186 this machine is behind a firewall, for the host
    unsigned char mUnknown187[9];
};

ASSERT_SIZE(EEWonNet, 0x190);

#endif
