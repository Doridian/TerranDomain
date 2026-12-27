// EESEAQuickSaveLoad: quick saving and loading in the scenario editor (from RTTI).
#ifndef EE_EESEAQUICKSAVELOAD_H
#define EE_EESEAQUICKSAVELOAD_H

#include "../common/StaticAssert.h"
#include "EEAQuickSaveLoad.h"

class EESEAQuickSaveLoad : public EEAQuickSaveLoad {
public:
    EESEAQuickSaveLoad(const UString &extension) : EEAQuickSaveLoad(extension) {}

    virtual ~EESEAQuickSaveLoad() {}

    virtual void FUN_0040164c();
};

ASSERT_SIZE(EESEAQuickSaveLoad, 0x2c);

#endif
