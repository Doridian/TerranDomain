#include "GE2DPoint.h"

#include "ErrorSystem.h"
#include "FSFile.h"
#include "GE3DLine.h"
#include "UString.h"

const UString GE2DPoint::sPointCoordXStringID("GE2DPoint-X");
const UString GE2DPoint::sPointCoordYStringID("GE2DPoint-Y");
const UString GE2DPoint::sPointCoordZStringID("GE2DPoint-Z");

void GE2DPoint::InterpolateTo(const GE2DPoint &end, float step, std::vector<GE2DPoint> &points) const
{
    GE2DPoint result;
    GE3DPoint start(mX, mY, 0.0f);
    GE3DPoint last(end.mX, end.mY, 0.0f);
    GE3DPoint point;
    GE3DLine line;
    GEVector direction;
    float at = 0.0f;
    float endAt;

    points.clear();
    if (*this != end) {
        direction.SetX(end.mX - mX);
        direction.SetY(end.mY - mY);
        direction.Normalize();
        direction.SetX(direction.GetX() * step);
        direction.SetY(direction.GetY() * step);
        line.SetStart(start);
        line.SetDirection(direction);
        if (!line.SolveForX(last.GetX(), endAt))
            line.SolveForY(last.GetY(), endAt);
        while (at < endAt) {
            line.GetPointAt(at, point);
            result.SetX(point.GetX());
            result.SetY(point.GetY());
            points.push_back(result);
            at += step;
        }
    }
    points.push_back(end);
}

S32 GE2DPoint::Load(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Read(mX);
        if (result == keseOK)
            result = file.Read(mY);
        return result;
    }
    return kErrorNotOpen;
}

void GE2DPoint::RotatePoint(float angle, const GE2DPoint &center)
{
    GE2DPoint origin;
    GE2DPoint offset(mX - center.mX, mY - center.mY);
    float distance = offset.DistanceTo(origin);
    float newAngle = UMArcTan2(offset.mY, offset.mX) + angle;
    mX = UMCos(newAngle) * distance + center.mX;
    mY = UMSin(newAngle) * distance + center.mY;
}

void GE2DPoint::RotatePoint(float angle, const GE2DPoint &center, GE2DPoint &result) const
{
    GE2DPoint origin;
    GE2DPoint offset(mX - center.mX, mY - center.mY);
    float distance = offset.DistanceTo(origin);
    float newAngle = UMArcTan2(offset.mY, offset.mX) + angle;
    result.mX = UMCos(newAngle) * distance + center.mX;
    result.mY = UMSin(newAngle) * distance + center.mY;
}

S32 GE2DPoint::Save(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Write(mX);
        if (result == keseOK)
            result = file.Write(mY);
        return result;
    }
    return kErrorNotOpen;
}
