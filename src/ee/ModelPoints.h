// Places on a model that something is attached to: a point of its geometry,
// moved by the frame's transformations up to the root. The code lies between
// EEStartingResources's and EETerrainColorTable's; nothing names it.
#ifndef EE_MODELPOINTS_H
#define EE_MODELPOINTS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

#include <vector>

class GEModel;

struct ModelPoint_004d4d8e {
    ModelPoint_004d4d8e(GEModel *model, U32 point);

    GEModel *mModel;                                // referenced
    U32 mPoint;
};

ASSERT_SIZE(ModelPoint_004d4d8e, 0x8);

class ModelPoints_00570597 {
public:
    ModelPoints_00570597() {}
    ~ModelPoints_00570597() { FUN_004d4d49(); }

    void FUN_004d3c73(GEModel *model, U32 point);   // adds one
    void FUN_004d4d49();                            // empties it

    std::vector<ModelPoint_004d4d8e *> mPoints;
};

ASSERT_SIZE(ModelPoints_00570597, 0x10);

#endif
