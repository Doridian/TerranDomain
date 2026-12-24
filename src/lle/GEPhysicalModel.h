// GEPhysicalModel: a model with a place, a size and an animation frame, to
// draw and to find what it touches (lle's exports). Its functions in the .cpp
// aren't decompiled yet.
#ifndef LLE_GEPHYSICALMODEL_H
#define LLE_GEPHYSICALMODEL_H

#include "GE3DLine.h"
#include "GEModel.h"

class GEViewport;

class LLE_API GEPhysicalModel {
public:
    GEPhysicalModel() : mModel(0), mScale(1.0f), mFrame(0) {}
    GEPhysicalModel(const GEPhysicalModel &other);
    GEPhysicalModel(GEModel *model, const GETransformation &location, float scale);
    ~GEPhysicalModel();

    GEPhysicalModel &operator=(const GEPhysicalModel &other);

    U32 GetFrame() const { return mFrame; }
    const GETransformation &GetLocation() const { return mLocation; }
    GEModel *GetModel() const { return mModel; }
    float GetScale() const { return mScale; }

    void SetFrame(U32 frame) { mFrame = frame; }
    void SetLocation(const GETransformation &location) { mLocation = location; }
    void SetLocationAndScale(const GETransformation &location, float scale)
    {
        mLocation = location;
        mScale = scale;
    }
    void SetLocationXY(float x, float y) { mLocation.SetX(x); mLocation.SetY(y); }
    void SetLocationXYZ(const GE3DPoint &point)
    {
        mLocation.SetX(point.GetX());
        mLocation.SetY(point.GetY());
        mLocation.SetZ(point.GetZ());
    }
    void SetModel(GEModel *model);                  // takes a reference of its own
    void SetScale(float scale) { mScale = scale; }

private:
    GETransformation mLocation;
    GEModel *mModel;
    float mScale;
    U32 mFrame;
};

ASSERT_SIZE(GEPhysicalModel, 0x4c);

#endif
