// EESEATechTree: technologies are given to or taken from a player in the scenario editor (from RTTI).
#ifndef EE_EESEATECHTREE_H
#define EE_EESEATECHTREE_H

#include "../common/StaticAssert.h"
#include "EEAction.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

class EESEATechTree : public EEAction {
public:
    EESEATechTree(U32 first, U32 last, U32 player, bool isAvailable)
        : mFirst(first), mLast(last), mPlayer(player), mIsAvailable(isAvailable)
    {
        gUserInterfaceThread->FUN_0066192f(this);
    }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    U32 mFirst;                     // c  what is chosen in the list (these are our names)
    U32 mLast;                      // 10
    U32 mPlayer;                    // 14 not used
    bool mIsAvailable;              // 18 the list is that of those the player has
};

ASSERT_SIZE(EESEATechTree, 0x1c);

#endif
