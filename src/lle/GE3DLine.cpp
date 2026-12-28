#include "GE3DLine.h"

#include "ErrorSystem.h"
#include "FSFile.h"
#include "GE3DPlane.h"

bool GE3DLine::Intersects(const GE3DPoint &center, float radius, float &at) const
{
    GEVector offset(mStart.GetX() - center.GetX(), mStart.GetY() - center.GetY(), mStart.GetZ() - center.GetZ());
    float a = mDirection.GetMagnitudeSquared();
    float b = 2.0f * (mDirection.GetX() * offset.GetX() + mDirection.GetY() * offset.GetY()
                      + mDirection.GetZ() * offset.GetZ());
    float c = UM_SQUARE(center.GetX()) + UM_SQUARE(center.GetY()) + UM_SQUARE(center.GetZ())
        + UM_SQUARE(mStart.GetX()) + UM_SQUARE(mStart.GetY()) + UM_SQUARE(mStart.GetZ())
        - 2.0f * (center.GetX() * mStart.GetX() + center.GetY() * mStart.GetY() + center.GetZ() * mStart.GetZ())
        - UM_SQUARE(radius);
    float discriminant = b * b - 4.0f * a * c;

    if (discriminant < 0.0f)
        return false;
    if (discriminant > 0.0f) {
        float root = (float)sqrt(discriminant);
        float scale = 1.0f / (2.0f * a);
        float first = (root - b) * scale;
        float second = (-b - root) * scale;
        if (UMAbs(first) < UMAbs(second))
            at = first;
        else
            at = second;
    } else
        at = -(b / (2.0f * a));
    return true;
}

#define kNearZero 0.0001f

static const float kTolerance = 0.05f;

bool GE3DLine::Intersects(const GE3DLine &other, float &at, float &otherAt) const
{
    bool result = false;
    GEVector offset(mStart.GetX() - other.mStart.GetX(), mStart.GetY() - other.mStart.GetY(),
                    mStart.GetZ() - other.mStart.GetZ());
    float crossXY = mDirection.GetX() * other.mDirection.GetY() - other.mDirection.GetX() * mDirection.GetY();
    float crossXZ = mDirection.GetX() * other.mDirection.GetZ() - other.mDirection.GetX() * mDirection.GetZ();
    float crossYZ = mDirection.GetY() * other.mDirection.GetZ() - other.mDirection.GetY() * mDirection.GetZ();

    float scale;
    float first;
    float second;
    float distance;

    // in the first plane that shows them crossing; then the third coordinate has to agree
    if ((crossXY >= -kNearZero && crossXY <= kNearZero)
        || ((offset.GetX() >= -kNearZero && offset.GetX() <= kNearZero)
            && (offset.GetY() >= -kNearZero && offset.GetY() <= kNearZero))) {
        if ((crossYZ >= -kNearZero && crossYZ <= kNearZero)
            || ((offset.GetY() >= -kNearZero && offset.GetY() <= kNearZero)
                && (offset.GetZ() >= -kNearZero && offset.GetZ() <= kNearZero))) {
            if ((crossXZ < -kNearZero || crossXZ > kNearZero)
                && ((offset.GetX() < -kNearZero || offset.GetX() > kNearZero)
                    || (offset.GetZ() < -kNearZero || offset.GetZ() > kNearZero))) {
                scale = 1.0f / crossXZ;
                first = (other.mDirection.GetX() * offset.GetZ() - other.mDirection.GetZ() * offset.GetX()) * scale;
                second = (mDirection.GetX() * offset.GetZ() - mDirection.GetZ() * offset.GetX()) * scale;
                distance = (mStart.GetY() + mDirection.GetY() * first)
                    - (other.mStart.GetY() + other.mDirection.GetY() * second);
                if (distance > -kTolerance && distance < kTolerance)
                    result = true;
                else
                    result = false;
                at = first;
                otherAt = second;
            }
        } else {
            scale = 1.0f / crossYZ;
            first = (other.mDirection.GetY() * offset.GetZ() - other.mDirection.GetZ() * offset.GetY()) * scale;
            second = (mDirection.GetY() * offset.GetZ() - mDirection.GetZ() * offset.GetY()) * scale;
            distance = (mStart.GetX() + mDirection.GetX() * first)
                - (other.mStart.GetX() + other.mDirection.GetX() * second);
            if (distance > -kTolerance && distance < kTolerance)
                result = true;
            else
                result = false;
            at = first;
            otherAt = second;
        }
    } else {
        scale = 1.0f / crossXY;
        first = (other.mDirection.GetX() * offset.GetY() - other.mDirection.GetY() * offset.GetX()) * scale;
        second = (mDirection.GetX() * offset.GetY() - mDirection.GetY() * offset.GetX()) * scale;
        distance = (mStart.GetZ() + mDirection.GetZ() * first)
            - (other.mStart.GetZ() + other.mDirection.GetZ() * second);
        if (distance > -kTolerance && distance < kTolerance)
            result = true;
        else
            result = false;
        at = first;
        otherAt = second;
    }
    return result;
}

bool GE3DLine::IntersectsIn2D(const GE3DLine &other, float &at, float &otherAt) const
{
    GE2DPoint offset(mStart.GetX() - other.mStart.GetX(), mStart.GetY() - other.mStart.GetY());
    float cross = mDirection.GetX() * other.mDirection.GetY() - mDirection.GetY() * other.mDirection.GetX();
    bool result;

    if (cross != 0.0f) {
        float scale = 1.0f / cross;
        result = true;
        at = (other.mDirection.GetX() * offset.GetY() - other.mDirection.GetY() * offset.GetX()) * scale;
        // the brackets decide which of the two is loaded first
        otherAt = (offset.GetY() * (mDirection.GetX()) - mDirection.GetY() * offset.GetX()) * scale;
    } else
        result = false;
    return result;
}

bool GE3DLine::Intersects(const GE3DPlane &plane, float &at) const
{
    GEVector offset(plane.GetPoint().GetX() - mStart.GetX(), plane.GetPoint().GetY() - mStart.GetY(),
                    plane.GetPoint().GetZ() - mStart.GetZ());
    float slope = plane.GetNormal().DotProduct(mDirection);

    if (slope != 0.0f) {
        at = offset.DotProduct(plane.GetNormal()) / slope;
        return true;
    }
    return false;
}

bool GE3DLine::SolveForX(float x, float &at) const
{
    float slope = mDirection.GetX();
    if (slope != 0.0f) {
        at = (x - mStart.GetX()) / slope;
        return true;
    }
    return false;
}

bool GE3DLine::SolveForX(float x, float &at, GE3DPoint &point) const
{
    float slope = mDirection.GetX();
    if (slope != 0.0f) {
        at = (x - mStart.GetX()) / slope;
        point.SetX(x);
        point.SetY(mStart.GetY() + mDirection.GetY() * at);
        point.SetZ(mStart.GetZ() + mDirection.GetZ() * at);
        return true;
    }
    return false;
}

bool GE3DLine::SolveForY(float y, float &at) const
{
    float slope = mDirection.GetY();
    if (slope != 0.0f) {
        at = (y - mStart.GetY()) / slope;
        return true;
    }
    return false;
}

bool GE3DLine::SolveForY(float y, float &at, GE3DPoint &point) const
{
    float slope = mDirection.GetY();
    if (slope != 0.0f) {
        at = (y - mStart.GetY()) / slope;
        point.SetX(mStart.GetX() + mDirection.GetX() * at);
        point.SetY(y);
        point.SetZ(mStart.GetZ() + mDirection.GetZ() * at);
        return true;
    }
    return false;
}

bool GE3DLine::SolveForZ(float z, float &at) const
{
    float slope = mDirection.GetZ();
    if (slope != 0.0f) {
        at = (z - mStart.GetZ()) / slope;
        return true;
    }
    return false;
}

bool GE3DLine::SolveForZ(float z, float &at, GE3DPoint &point) const
{
    float slope = mDirection.GetZ();
    if (slope != 0.0f) {
        at = (z - mStart.GetZ()) / slope;
        point.SetX(mStart.GetX() + mDirection.GetX() * at);
        point.SetY(mStart.GetY() + mDirection.GetY() * at);
        point.SetZ(z);
        return true;
    }
    return false;
}

S32 GE3DLine::Load(FSFile &file)
{
    S32 result = mStart.Load(file);
    if (result == keseOK)
        result = mDirection.Load(file);
    return result;
}

S32 GE3DLine::Save(FSFile &file) const
{
    S32 result = mStart.Save(file);
    if (result == keseOK)
        result = mDirection.Save(file);
    return result;
}
