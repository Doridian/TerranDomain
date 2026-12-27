// EEAJoinOrHostAGame: connects to a game, or opens one to others (from RTTI).
#ifndef EE_EEAJOINORHOSTAGAME_H
#define EE_EEAJOINORHOSTAGAME_H

#include "../common/StaticAssert.h"
#include "../lle/UWideString.h"
#include "EEAction.h"

class EEAJoinOrHostAGame : public EEAction {
public:
    // how, by what each does (our names)
    enum Kind {
        kHost = 0,
        kJoinDetected = 1,              // one that the network plug-in has found, by its name
        kJoinAddress = 2,               // one at an address
        kJoinAddressFromLobby = 3,
        kHostFromLobby = 4
    };

    EEAJoinOrHostAGame(S32 kind, const UWideString &playerName, const UWideString &game);
    virtual ~EEAJoinOrHostAGame();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    S32 mKind;                          // c
    UWideString mPlayerName;            // 10
    UWideString mGame;                  // 24  its name or address
};

ASSERT_SIZE(EEAJoinOrHostAGame, 0x38);

bool FUN_004031e8(const UWideString &name);     // whether it can be a player's or a game's name

#endif
