// EEAUserPauseGame: the player stops the game or lets it go on (from RTTI).
#ifndef EE_EEAUSERPAUSEGAME_H
#define EE_EEAUSERPAUSEGAME_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EEAUserPauseGame : public EEAction {
public:
    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
};

ASSERT_SIZE(EEAUserPauseGame, 0xc);

#endif
