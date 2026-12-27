#include "ModelPoints.h"

#include "../lle/GE3DPoint.h"
#include "../lle/GEModel.h"

void ModelPoints_00570597::FUN_004d4d49()
{
    for (U32 i = 0; i < mPoints.size(); i++) {
        ModelPoint_004d4d8e *point = mPoints[i];
        if (point != NULL) {
            point->mModel->Dereference();
            delete point;
        }
        mPoints[i] = NULL;
    }
    mPoints.clear();
}

void ModelPoints_00570597::FUN_004d3c73(GEModel *model, U32 point)
{
    mPoints.push_back(new ModelPoint_004d4d8e(model, point));
}

void ModelPoint_004d4d8e::FUN_004d4d8e(U32 frame, GE3DPoint &location)
{
    GE3DPoint to(mModel->GetTagPoint(mPoint, frame));
    GE3DPoint from;

    for (GEModel *model = mModel; model != NULL; model = model->GetParentModel()) {
        from = to;
        model->GetInternalTransform(frame).Apply(from, to);
    }
    location = to;
}

void ModelPoint_004d4d8e::FUN_004d4e19(U32 frame, const GETransformation &turret, GE3DPoint &location)
{
    GE3DPoint point(mModel->GetTagPoint(mPoint, frame));
    GE3DPoint to;
    GE3DPoint from;
    GEModel *model = mModel;

    turret.Apply(point, to);
    while (model != NULL) {
        from = to;
        model->GetInternalTransform(frame).Apply(from, to);
        model = model->GetParentModel();
    }
    location = to;
}

void ModelPoint_004d4d8e::FUN_004d4ec4(U32 frame, const GETransformation &unit, GE3DPoint &location)
{
    GE3DPoint to(mModel->GetTagPoint(mPoint, frame));
    GE3DPoint from;

    for (GEModel *model = mModel; model != NULL; model = model->GetParentModel()) {
        from = to;
        model->GetInternalTransform(frame).Apply(from, to);
    }
    unit.Apply(to, location);
}

void ModelPoint_004d4d8e::FUN_004d4f4b(U32 frame, const GETransformation &unit, const GETransformation &turret,
                                       GE3DPoint &location)
{
    GE3DPoint point(mModel->GetTagPoint(mPoint, frame));
    GE3DPoint to;
    GE3DPoint from;
    GEModel *model = mModel;

    turret.Apply(point, to);
    while (model != NULL) {
        from = to;
        model->GetInternalTransform(frame).Apply(from, to);
        model = model->GetParentModel();
    }
    unit.Apply(to, location);
}

void ModelPoint_004d4d8e::FUN_004d4ff2(U32 frame, const GETransformation &unit, const GETransformation &turret,
                                       GETransformation &result)
{
    GETransformation to(turret);

    for (GEModel *model = mModel; model != NULL; model = model->GetParentModel()) {
        GETransformation from(true);        // nothing set

        from = to;
        model->GetInternalTransform(frame).Apply(from, to);
    }
    unit.Apply(to, result);
}
