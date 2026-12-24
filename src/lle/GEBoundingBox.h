// GEBoundingBox: a box along the axes (lle's exports). x goes to the right, y
// to the back, z up.
#ifndef LLE_GEBOUNDINGBOX_H
#define LLE_GEBOUNDINGBOX_H

#include "GETransformation.h"

class FSFileSpec;

class LLE_API GEBoundingBox {
public:
    GEBoundingBox() : mBottomLeftFront(0.0f, 0.0f, 0.0f), mTopRightBack(1.0f, 1.0f, 1.0f) { ComputeDimensions(); }
    GEBoundingBox(const GE3DPoint &bottomLeftFront, const GE3DPoint &topRightBack)
    {
        Define(bottomLeftFront, topRightBack);
    }
    ~GEBoundingBox() {}

    GEBoundingBox &operator=(const GEBoundingBox &other)
    {
        mBottomLeftFront = other.mBottomLeftFront;
        mTopRightBack = other.mTopRightBack;
        ComputeDimensions();
        return *this;
    }

    // whichever of the coordinates are the wrong way round are swapped
    void Define(const GE3DPoint &bottomLeftFront, const GE3DPoint &topRightBack)
    {
        mBottomLeftFront = bottomLeftFront;
        mTopRightBack = topRightBack;
        ComputeDimensions();
    }
    void SetBottomLeftFront(const GE3DPoint &point) { mBottomLeftFront = point; ComputeDimensions(); }
    void SetTopRightBack(const GE3DPoint &point) { mTopRightBack = point; ComputeDimensions(); }
    const GE3DPoint &GetBottomLeftFront() const { return mBottomLeftFront; }
    const GE3DPoint &GetTopRightBack() const { return mTopRightBack; }
    float GetWidth() const { return mWidth; }
    float GetHeight() const { return mHeight; }
    float GetDepth() const { return mDepth; }

    bool Contains(const GE3DPoint &point) const;
    bool Intersects(const GEBoundingBox &other) const;
    // the first place on the line, also when it doesn't (0 then)
    bool Intersects(const GE3DLine &line, float &at) const;
    // the box around this one, turned
    void Transform(const GETransformation &transformation, GEBoundingBox &result) const;

    S32 Load(FSFileSpec &file);
    S32 Save(FSFileSpec &file);

private:
    void ComputeDimensions();
    // when the line meets the plane within the box, sets at to whichever is
    // nearer, there or nearest; to there when it's the first
    bool LineToPlaneIntersection(const GE3DLine &line, const GE3DPlane &plane, float nearest, float &at,
                                 bool first) const;
    void TransformPoint(const GETransformation &transformation, const GE3DPoint &point, GE3DPoint &least,
                        GE3DPoint &greatest, bool first) const;

    GE3DPoint mBottomLeftFront;
    GE3DPoint mTopRightBack;
    float mWidth;
    float mHeight;
    float mDepth;
};

ASSERT_SIZE(GEBoundingBox, 0x24);

#endif
