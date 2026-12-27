// Places on a model that something is attached to: a point of its geometry,
// moved by the frame's transformations up to the root. The code lies between
// EEStartingResources's and EETerrainColorTable's; nothing names it.
#ifndef EE_MODELPOINTS_H
#define EE_MODELPOINTS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GEModel.h"
#include "../lle/GETransformation.h"

#include <vector>

class GE3DPoint;

struct ModelPoint_004d4d8e {
    ModelPoint_004d4d8e(GEModel *model, U32 point) : mModel(model)
    {
        mModel->Reference();
        mPoint = point;
    }

    void FUN_004d4d8e(U32 frame, GE3DPoint &location);          // where it is in a frame
    // the same after a turret's own turn, and in the world
    void FUN_004d4e19(U32 frame, const GETransformation &turret, GE3DPoint &location);
    void FUN_004d4ec4(U32 frame, const GETransformation &unit, GE3DPoint &location);
    void FUN_004d4f4b(U32 frame, const GETransformation &unit, const GETransformation &turret, GE3DPoint &location);
    void FUN_004d4ff2(U32 frame, const GETransformation &unit, const GETransformation &turret, GETransformation &result);

    GEModel *GetModel() const { return mModel; }    // (our name)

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

    // scales the axes of a transformation, for FUN_004d4ec4. It has nothing of the points.
    void FUN_004daa16(GETransformation &transformation, float scale)
    {
        transformation.SetElement(0, 0, transformation.GetElement(0, 0) * scale);
        transformation.SetElement(0, 1, transformation.GetElement(0, 1) * scale);
        transformation.SetElement(0, 2, transformation.GetElement(0, 2) * scale);
        transformation.SetElement(1, 0, transformation.GetElement(1, 0) * scale);
        transformation.SetElement(1, 1, transformation.GetElement(1, 1) * scale);
        transformation.SetElement(1, 2, transformation.GetElement(1, 2) * scale);
        transformation.SetElement(2, 0, transformation.GetElement(2, 0) * scale);
        transformation.SetElement(2, 1, transformation.GetElement(2, 1) * scale);
        transformation.SetElement(2, 2, transformation.GetElement(2, 2) * scale);
    }

    U32 GetCount() const { return mPoints.size(); }                 // these two are our names
    ModelPoint_004d4d8e *GetPoint(U32 index) { return mPoints[index]; }
    ModelPoint_004d4d8e *GetConstPoint(U32 index) const { return mPoints[index]; }     // the same, inline with other code (our name)

    std::vector<ModelPoint_004d4d8e *> mPoints;
};

ASSERT_SIZE(ModelPoints_00570597, 0x10);

#endif
