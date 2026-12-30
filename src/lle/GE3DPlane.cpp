#include "GE3DPlane.h"

#include "ErrorSystem.h"
#include "FSFile.h"

void GE3DPlane::Define(const GE3DPoint &first, const GE3DPoint &second, const GE3DPoint &third)
{
    GEVector toFirst(first.GetX() - second.GetX(), first.GetY() - second.GetY(), first.GetZ() - second.GetZ());
    GEVector toSecond(second.GetX() - third.GetX(), second.GetY() - third.GetY(), second.GetZ() - third.GetZ());

    mPoint = first;
    toSecond.CrossProduct(toFirst, mNormal);
    mNormal.Normalize();
}

bool GE3DPlane::Intersects(const GE3DPlane &other, GE3DLine &line) const
{
    GE3DPoint point = mPoint;
    GE3DLine inPlane;
    GEVector normal = mNormal;
    GEVector direction;
    GEVector toOther;
    float at;

    normal.CrossProduct(other.mNormal, direction);
    if (direction.GetMagnitudeSquared() > (float)(0.00001f * 0.00001f)) {
        normal.CrossProduct(direction, toOther);
        inPlane.SetStart(point);
        inPlane.SetDirection(toOther);
        inPlane.Intersects(other, at);
        inPlane.GetPointAt(at, point);
        line.SetStart(point);
        line.SetDirection(direction);
        return true;
    }
    return false;
}

bool GE3DPlane::IsPointAbovePlane(const GE3DPoint &point) const
{
    GEVector offset(point.GetX() - mPoint.GetX(), point.GetY() - mPoint.GetY(), point.GetZ() - mPoint.GetZ());
    return mNormal.DotProduct(offset) > 0.0f;
}

bool GE3DPlane::IsPointBelowPlane(const GE3DPoint &point) const
{
    GEVector offset(point.GetX() - mPoint.GetX(), point.GetY() - mPoint.GetY(), point.GetZ() - mPoint.GetZ());
    return mNormal.DotProduct(offset) < 0.0f;
}

bool GE3DPlane::IsPointOnOrAbovePlane(const GE3DPoint &point) const
{
    GEVector offset(point.GetX() - mPoint.GetX(), point.GetY() - mPoint.GetY(), point.GetZ() - mPoint.GetZ());
    return mNormal.DotProduct(offset) >= 0.0f;
}

bool GE3DPlane::IsPointOnOrBelowPlane(const GE3DPoint &point) const
{
    GEVector offset(point.GetX() - mPoint.GetX(), point.GetY() - mPoint.GetY(), point.GetZ() - mPoint.GetZ());
    return mNormal.DotProduct(offset) <= 0.0f;
}

bool GE3DPlane::IsPointOnPlane(const GE3DPoint &point) const
{
    GEVector offset(point.GetX() - mPoint.GetX(), point.GetY() - mPoint.GetY(), point.GetZ() - mPoint.GetZ());
    offset.Normalize();
    KEPT cosine = mNormal.DotProduct(offset);
    return cosine > -0.000001f && cosine < 0.000001f;
}

S32 GE3DPlane::Load(FSFile &file)
{
    S32 result = mPoint.Load(file);
    if (result == keseOK)
        result = mNormal.Load(file);
    return result;
}

S32 GE3DPlane::Save(FSFile &file)
{
    S32 result = mPoint.Save(file);
    if (result == keseOK)
        result = mNormal.Save(file);
    return result;
}
