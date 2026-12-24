#include "GE3DPoint.h"

#include "ErrorSystem.h"
#include "FSFile.h"
#include "GE3DLine.h"
#include "GETransformation.h"
#include "UString.h"

const UString GE3DPoint::mPointXStringID("GE3DPoint-PointX");
const UString GE3DPoint::mPointYStringID("GE3DPoint-PointY");
const UString GE3DPoint::mPointZStringID("GE3DPoint-PointZ");

GE3DPoint::GE3DPoint(const GETransformation &transformation)
{
    mX = transformation.GetX();
    mY = transformation.GetY();
    mZ = transformation.GetZ();
}

bool GE3DPoint::operator==(const GETransformation &transformation) const
{
    return GetX() == transformation.GetX() && GetY() == transformation.GetY() && GetZ() == transformation.GetZ();
}

void GE3DPoint::InterpolateTo(const GE3DPoint &end, float step, std::vector<GE3DPoint> &points) const
{
    GE3DPoint point;
    GE3DLine line;
    GEVector direction;
    float at = 0.0f;
    float endAt;

    points.clear();
    if (*this != end) {
        ComputeVectorTo(end, direction);
        direction.Normalize();
        direction.SetX(direction.GetX() * step);
        direction.SetY(direction.GetY() * step);
        direction.SetZ(direction.GetZ() * step);
        line.Define(*this, direction);
        if (!line.SolveForX(end.mX, endAt))
            if (!line.SolveForY(end.mY, endAt))
                line.SolveForZ(end.GetZ(), endAt);
        while (at < endAt) {
            line.GetPointAt(at, point);
            points.push_back(point);
            at += step;
        }
    }
    points.push_back(end);
}

S32 GE3DPoint::Load(FSFile &file)
{
    if (file.GetIsOpen()) {
        S32 result = file.Read(mX);
        if (result == keseOK) {
            result = file.Read(mY);
            if (result == keseOK)
                result = file.Read(mZ);
        }
        return result;
    }
    return kErrorNotOpen;
}

S32 GE3DPoint::Save(FSFile &file) const
{
    if (file.GetIsOpen()) {
        S32 result = file.Write(mX);
        if (result == keseOK) {
            result = file.Write(mY);
            if (result == keseOK)
                result = file.Write(mZ);
        }
        return result;
    }
    return kErrorNotOpen;
}
