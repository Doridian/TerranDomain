// EEARemovePlayer: a player has left the game that is hosted here (from RTTI).
#ifndef EE_EEAREMOVEPLAYER_H
#define EE_EEAREMOVEPLAYER_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EEARemovePlayer : public EEAction {
public:
    EEARemovePlayer(unsigned char slot, bool wasBooted, bool unknowne)
        : mWasBooted(wasBooted)
    {
        mSlot = slot;
        mUnknowne = unknowne;
    }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    unsigned char mSlot;            // c  BootPlayer's arguments
    bool mWasBooted;                // d
    bool mUnknowne;                 // e
};

ASSERT_SIZE(EEARemovePlayer, 0x10);

#endif
