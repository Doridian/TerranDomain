// EESEATechTree: technologies are given to or taken from a player in the scenario editor (from RTTI).
#ifndef EE_EESEATECHTREE_H
#define EE_EESEATECHTREE_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EESEATechTree : public EEAction {
public:
    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    U32 mFirst;                     // c  what is chosen in the list (these are our names)
    U32 mLast;                      // 10
    U32 mUnknown14;                 // 14
    bool mIsAvailable;              // 18 the list is that of those the player has
};

ASSERT_SIZE(EESEATechTree, 0x1c);

#endif
