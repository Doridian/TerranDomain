#include "GEBoundingBox.h"

#include "ErrorSystem.h"
#include "FSFileSpec.h"

void GEBoundingBox::ComputeDimensions()
{
    if (mBottomLeftFront.GetX() > mTopRightBack.GetX()) {
        float x = mBottomLeftFront.GetX();
        mBottomLeftFront.SetX(mTopRightBack.GetX());
        mTopRightBack.SetX(x);
    }
    if (mBottomLeftFront.GetY() > mTopRightBack.GetY()) {
        float y = mBottomLeftFront.GetY();
        mBottomLeftFront.SetY(mTopRightBack.GetY());
        mTopRightBack.SetY(y);
    }
    if (mBottomLeftFront.GetZ() > mTopRightBack.GetZ()) {
        float z = mBottomLeftFront.GetZ();
        mBottomLeftFront.SetZ(mTopRightBack.GetZ());
        mTopRightBack.SetZ(z);
    }
    mWidth = mTopRightBack.GetX() - mBottomLeftFront.GetX();
    mHeight = mTopRightBack.GetZ() - mBottomLeftFront.GetZ();
    mDepth = mTopRightBack.GetY() - mBottomLeftFront.GetY();
}

#define kTolerance 0.00001f

bool GEBoundingBox::Contains(const GE3DPoint &point) const
{
    if (point.GetX() >= mBottomLeftFront.GetX() - kTolerance && point.GetY() >= mBottomLeftFront.GetY() - kTolerance
        && point.GetZ() >= mBottomLeftFront.GetZ() - kTolerance && point.GetX() <= mTopRightBack.GetX() + kTolerance
        && point.GetY() <= mTopRightBack.GetY() + kTolerance && point.GetZ() <= mTopRightBack.GetZ() + kTolerance)
        return true;
    return false;
}

bool GEBoundingBox::Intersects(const GEBoundingBox &other) const
{
    if (mBottomLeftFront.GetX() <= other.mTopRightBack.GetX()
        && mBottomLeftFront.GetY() <= other.mTopRightBack.GetY()
        && mBottomLeftFront.GetZ() <= other.mTopRightBack.GetZ()
        && mTopRightBack.GetX() >= other.mBottomLeftFront.GetX()
        && mTopRightBack.GetY() >= other.mBottomLeftFront.GetY()
        && mTopRightBack.GetZ() >= other.mBottomLeftFront.GetZ())
        return true;
    return false;
}

bool GEBoundingBox::Intersects(const GE3DLine &line, float &at) const
{
    GE3DPlane plane;
    GEVector front(0.0f, 1.0f, 0.0f);
    GEVector back(0.0f, -1.0f, 0.0f);
    GEVector top(0.0f, 0.0f, -1.0f);
    GEVector bottom(0.0f, 0.0f, 1.0f);
    GEVector left(1.0f, 0.0f, 0.0f);
    GEVector right(-1.0f, 0.0f, 0.0f);
    float nearest = 0.0f;
    bool result;

    plane.Define(mBottomLeftFront, front);
    result = LineToPlaneIntersection(line, plane, nearest, nearest, true);
    plane.Define(mTopRightBack, back);
    if (LineToPlaneIntersection(line, plane, nearest, nearest, !result))
        result = true;
    plane.Define(mTopRightBack, top);
    if (LineToPlaneIntersection(line, plane, nearest, nearest, !result))
        result = true;
    plane.Define(mBottomLeftFront, bottom);
    if (LineToPlaneIntersection(line, plane, nearest, nearest, !result))
        result = true;
    plane.Define(mBottomLeftFront, left);
    if (LineToPlaneIntersection(line, plane, nearest, nearest, !result))
        result = true;
    plane.Define(mTopRightBack, right);
    if (LineToPlaneIntersection(line, plane, nearest, nearest, !result))
        result = true;
    at = nearest;
    return result;
}

bool GEBoundingBox::LineToPlaneIntersection(const GE3DLine &line, const GE3DPlane &plane, float nearest, float &at,
                                            bool first) const
{
    GE3DPoint point;
    float there;

    bool result = line.Intersects(plane, there);
    if (result) {
        line.GetPointAt(there, point);
        result = Contains(point);
        if (result) {
            if (first || UMAbs(there) < UMAbs(nearest))
                at = there;
            else
                at = nearest;
        }
    }
    return result;
}

S32 GEBoundingBox::Load(FSFileSpec &file)
{
    S32 result = mBottomLeftFront.Load(file);
    if (result == keseOK) {
        result = mTopRightBack.Load(file);
        if (result == keseOK) {
            mWidth = mTopRightBack.GetX() - mBottomLeftFront.GetX();
            mHeight = mTopRightBack.GetZ() - mBottomLeftFront.GetZ();
            mDepth = mTopRightBack.GetY() - mBottomLeftFront.GetY();
        }
    }
    return result;
}

S32 GEBoundingBox::Save(FSFileSpec &file)
{
    S32 result = mBottomLeftFront.Save(file);
    if (result == keseOK)
        result = mTopRightBack.Save(file);
    return result;
}

void GEBoundingBox::Transform(const GETransformation &transformation, GEBoundingBox &result) const
{
    GE3DPoint least;
    GE3DPoint greatest;
    GE3DPoint corner;

    corner.SetXYZ(mBottomLeftFront.GetX(), mBottomLeftFront.GetY(), mBottomLeftFront.GetZ());
    TransformPoint(transformation, corner, least, greatest, true);
    corner.SetXYZ(mTopRightBack.GetX(), mBottomLeftFront.GetY(), mBottomLeftFront.GetZ());
    TransformPoint(transformation, corner, least, greatest, false);
    corner.SetXYZ(mBottomLeftFront.GetX(), mTopRightBack.GetY(), mBottomLeftFront.GetZ());
    TransformPoint(transformation, corner, least, greatest, false);
    corner.SetXYZ(mBottomLeftFront.GetX(), mBottomLeftFront.GetY(), mTopRightBack.GetZ());
    TransformPoint(transformation, corner, least, greatest, false);
    corner.SetXYZ(mTopRightBack.GetX(), mTopRightBack.GetY(), mTopRightBack.GetZ());
    TransformPoint(transformation, corner, least, greatest, false);
    corner.SetXYZ(mBottomLeftFront.GetX(), mTopRightBack.GetY(), mTopRightBack.GetZ());
    TransformPoint(transformation, corner, least, greatest, false);
    corner.SetXYZ(mTopRightBack.GetX(), mBottomLeftFront.GetY(), mTopRightBack.GetZ());
    TransformPoint(transformation, corner, least, greatest, false);
    corner.SetXYZ(mTopRightBack.GetX(), mTopRightBack.GetY(), mBottomLeftFront.GetZ());
    TransformPoint(transformation, corner, least, greatest, false);
    result.Define(least, greatest);
}

void GEBoundingBox::TransformPoint(const GETransformation &transformation, const GE3DPoint &point, GE3DPoint &least,
                                   GE3DPoint &greatest, bool first) const
{
    GE3DPoint moved;

    transformation.Apply(point, moved);
    if (!first) {
        if (moved.GetX() < least.GetX())
            least.SetX(moved.GetX());
        else if (moved.GetX() > greatest.GetX())
            greatest.SetX(moved.GetX());
        if (moved.GetY() < least.GetY())
            least.SetY(moved.GetY());
        else if (moved.GetY() > greatest.GetY())
            greatest.SetY(moved.GetY());
        if (moved.GetZ() < least.GetZ())
            least.SetZ(moved.GetZ());
        else if (moved.GetZ() > greatest.GetZ())
            greatest.SetZ(moved.GetZ());
    } else {
        least = moved;
        greatest = moved;
    }
}
