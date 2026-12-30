#include "GE3DLine.h"

#include "ErrorSystem.h"
#include "FSFile.h"
#include "GE3DPlane.h"

bool GE3DLine::Intersects(const GE3DPoint &center, float radius, float &at) const
{
    GEVector offset(mStart.GetX() - center.GetX(), mStart.GetY() - center.GetY(), mStart.GetZ() - center.GetZ());
    float a = mDirection.GetMagnitudeSquared();
#ifdef PORT
    // in the order that VC6 adds them in
    float b = 2.0f * (mDirection.GetZ() * offset.GetZ() + mDirection.GetY() * offset.GetY()
                      + mDirection.GetX() * offset.GetX());
    KEPT c = UM_SQUARE(mStart.GetX()) + UM_SQUARE(center.GetX()) + UM_SQUARE(mStart.GetY()) + UM_SQUARE(mStart.GetZ())
        + UM_SQUARE(center.GetY()) + UM_SQUARE(center.GetZ())
        - 2.0f * (center.GetX() * mStart.GetX() + center.GetY() * mStart.GetY() + center.GetZ() * mStart.GetZ())
        - UM_SQUARE(radius);
    float discriminant = b * b - c * a * 4.0f;
#else
    float b = 2.0f * (mDirection.GetX() * offset.GetX() + mDirection.GetY() * offset.GetY()
                      + mDirection.GetZ() * offset.GetZ());
    float c = UM_SQUARE(center.GetX()) + UM_SQUARE(center.GetY()) + UM_SQUARE(center.GetZ())
        + UM_SQUARE(mStart.GetX()) + UM_SQUARE(mStart.GetY()) + UM_SQUARE(mStart.GetZ())
        - 2.0f * (center.GetX() * mStart.GetX() + center.GetY() * mStart.GetY() + center.GetZ() * mStart.GetZ())
        - UM_SQUARE(radius);
    float discriminant = b * b - 4.0f * a * c;
#endif

    if (discriminant < 0.0f)
        return false;
    if (discriminant > 0.0f) {
        KEPT root = (KEPT)sqrt(discriminant);
        KEPT scale = 1.0f / (2.0f * a);
        float first = (root - b) * scale;
        KEPT second = (-b - root) * scale;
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
#ifdef PORT
    KEPT offsetX = mStart.GetX() - other.mStart.GetX();         // the only one of the three that isn't stored
#else
#define offsetX offset.GetX()
#endif
    float crossXY = mDirection.GetX() * other.mDirection.GetY() - other.mDirection.GetX() * mDirection.GetY();
    float crossXZ = mDirection.GetX() * other.mDirection.GetZ() - other.mDirection.GetX() * mDirection.GetZ();
    float crossYZ = mDirection.GetY() * other.mDirection.GetZ() - other.mDirection.GetY() * mDirection.GetZ();

    KEPT scale;
    float first;
    KEPT second;
    KEPT distance;

    // in the first plane that shows them crossing; then the third coordinate has to agree
    if ((crossXY >= -kNearZero && crossXY <= kNearZero)
        || ((offsetX >= -kNearZero && offsetX <= kNearZero)
            && (offset.GetY() >= -kNearZero && offset.GetY() <= kNearZero))) {
        if ((crossYZ >= -kNearZero && crossYZ <= kNearZero)
            || ((offset.GetY() >= -kNearZero && offset.GetY() <= kNearZero)
                && (offset.GetZ() >= -kNearZero && offset.GetZ() <= kNearZero))) {
            if ((crossXZ < -kNearZero || crossXZ > kNearZero)
                && ((offsetX < -kNearZero || offsetX > kNearZero)
                    || (offset.GetZ() < -kNearZero || offset.GetZ() > kNearZero))) {
                scale = 1.0f / crossXZ;
                first = (other.mDirection.GetX() * offset.GetZ() - other.mDirection.GetZ() * offsetX) * scale;
                second = (mDirection.GetX() * offset.GetZ() - mDirection.GetZ() * offsetX) * scale;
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
        first = (other.mDirection.GetX() * offset.GetY() - other.mDirection.GetY() * offsetX) * scale;
        second = (mDirection.GetX() * offset.GetY() - mDirection.GetY() * offsetX) * scale;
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
#ifdef PORT
    KEPT offsetX = mStart.GetX() - other.mStart.GetX();         // the point is in registers
    KEPT offsetY = mStart.GetY() - other.mStart.GetY();
#else
    GE2DPoint offset(mStart.GetX() - other.mStart.GetX(), mStart.GetY() - other.mStart.GetY());
#define offsetY offset.GetY()
#endif
    KEPT cross = mDirection.GetX() * other.mDirection.GetY() - mDirection.GetY() * other.mDirection.GetX();
    bool result;

    if (cross != 0.0f) {
        KEPT scale = 1.0f / cross;
        result = true;
        at = (other.mDirection.GetX() * offsetY - other.mDirection.GetY() * offsetX) * scale;
        // the brackets decide which of the two is loaded first
        otherAt = (offsetY * (mDirection.GetX()) - mDirection.GetY() * offsetX) * scale;
    } else
        result = false;
    return result;
}

bool GE3DLine::Intersects(const GE3DPlane &plane, float &at) const
{
    GEVector offset(plane.GetPoint().GetX() - mStart.GetX(), plane.GetPoint().GetY() - mStart.GetY(),
                    plane.GetPoint().GetZ() - mStart.GetZ());
    KEPT slope = plane.GetNormal().DotProduct(mDirection);

    if (slope != 0.0f) {
#ifdef PORT
        // the offset is in registers
        at = (((KEPT)plane.GetPoint().GetZ() - mStart.GetZ()) * plane.GetNormal().GetZ()
              + ((KEPT)plane.GetPoint().GetY() - mStart.GetY()) * plane.GetNormal().GetY()
              + ((KEPT)plane.GetPoint().GetX() - mStart.GetX()) * plane.GetNormal().GetX()) / slope;
#else
        at = offset.DotProduct(plane.GetNormal()) / slope;
#endif
        return true;
    }
    return false;
}

bool GE3DLine::SolveForX(float x, float &at) const
{
    KEPT slope = mDirection.GetX();
    if (slope != 0.0f) {
        at = (x - mStart.GetX()) / slope;
        return true;
    }
    return false;
}

bool GE3DLine::SolveForX(float x, float &at, GE3DPoint &point) const
{
    KEPT slope = mDirection.GetX();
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
    KEPT slope = mDirection.GetY();
    if (slope != 0.0f) {
        at = (y - mStart.GetY()) / slope;
        return true;
    }
    return false;
}

bool GE3DLine::SolveForY(float y, float &at, GE3DPoint &point) const
{
    KEPT slope = mDirection.GetY();
    if (slope != 0.0f) {
        KEPT exact = (y - mStart.GetY()) / slope;
        at = exact;
        point.SetX(mStart.GetX() + mDirection.GetX() * exact);
        point.SetY(y);
        point.SetZ(mStart.GetZ() + mDirection.GetZ() * at);
        return true;
    }
    return false;
}

bool GE3DLine::SolveForZ(float z, float &at) const
{
    KEPT slope = mDirection.GetZ();
    if (slope != 0.0f) {
        at = (z - mStart.GetZ()) / slope;
        return true;
    }
    return false;
}

bool GE3DLine::SolveForZ(float z, float &at, GE3DPoint &point) const
{
    KEPT slope = mDirection.GetZ();
    if (slope != 0.0f) {
        KEPT exact = (z - mStart.GetZ()) / slope;
        at = exact;
        point.SetX(mStart.GetX() + mDirection.GetX() * exact);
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
