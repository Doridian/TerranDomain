// GEPhysicalModel: a model with a place, a size and an animation frame, to
// draw and to find what it touches (lle's exports).
#ifndef LLE_GEPHYSICALMODEL_H
#define LLE_GEPHYSICALMODEL_H

#include "GE3DLine.h"
#include "GEModel.h"

class GEViewport;

class LLE_API GEPhysicalModel {
public:
    GEPhysicalModel() : mModel(0), mScale(1.0f), mFrame(0) {}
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

    // detail: 0 the spheres only, 1 the boxes, 2 the triangles
    bool Intersects(const GE3DLine &line, U32 detail, float &at, bool withinLine) const
    {
        return Intersects(mLocation, mModel, mFrame, line, detail, at, withinLine);
    }
    // other's model, in three scales more
    bool Intersects(const GEPhysicalModel *other, const GE3DLine &line, bool withLine, U32 detail, float xScale,
                    float yScale, float zScale) const
    {
        return Intersects(other->GetLocation(), other->GetModel(), other->GetFrame(), line, withLine, detail,
                          other->GetScale() * xScale, other->GetScale() * yScale, other->GetScale() * zScale);
    }
    bool Intersects(const GETransformation &location, const GEModel *model, U32 frame, float scale,
                    const GE3DLine &line, bool withLine, U32 detail, float xScale, float yScale, float zScale) const
    {
        return Intersects(location, model, frame, line, withLine, detail, scale * xScale, scale * yScale,
                          scale * zScale);
    }
    bool Intersects(const GEViewport &viewport, bool orthographic) const;

private:
    bool Intersects(const GETransformation &location, const GEModel *model, U32 frame, const GE3DLine &line,
                    U32 detail, float &at, bool withinLine) const;
    bool Intersects(const GETransformation &location, const GEModel *model, U32 frame, const GE3DLine &line,
                    bool withLine, U32 detail, float xScale, float yScale, float zScale) const;
    bool Intersects(const GETransformation &location, const GEModel *model, const GETransformation &otherTransform,
                    const GETransformation &otherInverse, float otherScale, const GEModel *other, U32 otherFrame,
                    U32 detail) const;

    GETransformation mLocation;
    GEModel *mModel;
    float mScale;
    U32 mFrame;
};

ASSERT_SIZE(GEPhysicalModel, 0x4c);

#endif
