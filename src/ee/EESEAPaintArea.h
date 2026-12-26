// EESEAPaintArea: the scenario editor chooses an area (from RTTI).
#ifndef EE_EESEAPAINTAREA_H
#define EE_EESEAPAINTAREA_H

#include "../common/StaticAssert.h"
#include "../lle/GERectangle.h"
#include "EEAction.h"

class EESEAPaintArea : public EEAction {
public:
    EESEAPaintArea(U32 x, U32 y);               // from this tile; and posts itself

    virtual void FUN_0040164c();                // shows it
    virtual void FUN_0056278e() {}

    void FUN_005980f4(U32 x, U32 y);            // to this one; posts itself if it's another than before

    GERectangle mArea;                          // c  (these are our names)
    S32 mFirstX;                                // 1c in tiles
    S32 mFirstY;                                // 20
    S32 mLastX;                                 // 24
    S32 mLastY;                                 // 28
};

ASSERT_SIZE(EESEAPaintArea, 0x2c);

#endif
