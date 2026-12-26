// EESEAPaintTerrain: ground of a kind is painted in the scenario editor, with what grows on it
// (from RTTI).
#ifndef EE_EESEAPAINTTERRAIN_H
#define EE_EESEAPAINTTERRAIN_H

#include "../common/StaticAssert.h"
#include "EESEAPaint.h"

#include <deque>

class EESEAPaintTerrain : public EESEAPaint {
public:
    EESEAPaintTerrain(U32 terrain, U32 colors) : mTerrain(terrain), mColors(colors) {}
    virtual ~EESEAPaintTerrain() {}

    virtual void FUN_0040164c();
    virtual bool FUN_00598362(S32 left, S32 top, S32 right, S32 bottom);

private:
    void FUN_00598b7a(S32 left, S32 right, S32 top, S32 bottom);    // sows what grows there

    std::deque<EEPaintBox> mBoxes;          // c  (these are our names)
    U32 mTerrain;                           // 20 a row of EETerrainTable
    U32 mColors;                            // 24
};

ASSERT_SIZE(EESEAPaintTerrain, 0x28);

#endif
