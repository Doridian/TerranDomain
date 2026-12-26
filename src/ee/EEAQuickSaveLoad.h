// EEAQuickSaveLoad: saves the game under a fixed name, or loads that one (from
// RTTI). It isn't decompiled yet: this is only what the interface needs of it.
#ifndef EE_EEAQUICKSAVELOAD_H
#define EE_EEAQUICKSAVELOAD_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class Class_00525793;

class EEAQuickSaveLoad : public EEAction {
public:
    virtual void FUN_0040164c();
    virtual void FUN_0056278e();

    unsigned char mUnknownc[0x10];
    Class_00525793 *mUnknown1c;                 // 1c
    unsigned char mUnknown20[8];
    bool mUnknown28;                            // 28 the graphics thread has stopped
};

ASSERT_SIZE(EEAQuickSaveLoad, 0x2c);

#endif
