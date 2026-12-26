// EEARedo: does the last undone action again (from RTTI).
#ifndef EE_EEAREDO_H
#define EE_EEAREDO_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EEARedo : public EEAction {
public:
    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
};

ASSERT_SIZE(EEARedo, 0xc);

#endif
