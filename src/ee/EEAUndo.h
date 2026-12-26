// EEAUndo: undoes the last action (from RTTI).
#ifndef EE_EEAUNDO_H
#define EE_EEAUNDO_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EEAUndo : public EEAction {
public:
    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
};

ASSERT_SIZE(EEAUndo, 0xc);

#endif
