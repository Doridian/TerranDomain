// EEASaveGame: saves the game (from RTTI).
#ifndef EE_EEASAVEGAME_H
#define EE_EEASAVEGAME_H

#include "../common/StaticAssert.h"
#include "EEAction.h"
#include "../lle/UString.h"

class EEASaveGame : public EEAction {
public:
    EEASaveGame(const UString &name, bool unknown2c, UString text);
    virtual ~EEASaveGame() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    UString mName;                  // c  FUN_00540aca's arguments
    UString mUnknown1c;             // 1c
    bool mUnknown2c;                // 2c
};

ASSERT_SIZE(EEASaveGame, 0x30);

#endif
