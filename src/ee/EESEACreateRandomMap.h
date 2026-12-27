// EESEACreateRandomMap: makes a map by one of the random maps' scripts in the scenario editor (from RTTI).
#ifndef EE_EESEACREATERANDOMMAP_H
#define EE_EESEACREATERANDOMMAP_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EESEACreateRandomMap : public EEAction {
public:
    EESEACreateRandomMap(U32 mapSize, U32 script);      // and has it done

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

private:
    U32 mMapSize;                               // c  as the game's options have it (these are our names)
    U32 mScript;                                // 10 its place in the list (RandomMapFiles.h)
};

ASSERT_SIZE(EESEACreateRandomMap, 0x14);

#endif
