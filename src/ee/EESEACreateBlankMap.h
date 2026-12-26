// EESEACreateBlankMap: makes a map of one kind of ground in the scenario editor, flat or by an elevation
// map (from RTTI).
#ifndef EE_EESEACREATEBLANKMAP_H
#define EE_EESEACREATEBLANKMAP_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EESEACreateBlankMap : public EEAction {
public:
    EESEACreateBlankMap(U32 width, U32 height, U32 terrain);    // and has it done

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

private:
    void FUN_005957f7();                        // makes the map, by the page's elevation map if one is chosen

    U32 mWidth;                                 // c  (these are our names)
    U32 mHeight;                                // 10
    U32 mTerrain;                               // 14 a row of EETerrainTable
};

ASSERT_SIZE(EESEACreateBlankMap, 0x18);

#endif
