// EEABootClientFromCanceledGame: the game this player had joined is off (from RTTI).
#ifndef EE_EEABOOTCLIENTFROMCANCELEDGAME_H
#define EE_EEABOOTCLIENTFROMCANCELEDGAME_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EEABootClientFromCanceledGame : public EEAction {
public:
    EEABootClientFromCanceledGame(S32 string, bool field_10) { mField_10 = field_10; mString = string; }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    S32 mString;                    // c  what is said about it: a string's number, 0 for nothing
    bool mField_10;                 // 10 the form isn't closed
};

ASSERT_SIZE(EEABootClientFromCanceledGame, 0x14);

#endif
