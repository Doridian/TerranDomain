// GE2DPoint: a point on the ground or the screen (lle's exports).
#ifndef LLE_GE2DPOINT_H
#define LLE_GE2DPOINT_H

#include "LLEApi.h"
#include "UMath.h"
#include "../common/Spend.h"
#include "../common/StaticAssert.h"

#include <vector>

class FSFile;
class UString;

class LLE_API GE2DPoint {
public:
    GE2DPoint() { mX = 0.0f; mY = 0.0f; }
#if defined(GE2DPOINT_XY_IMPORTED) && !defined(PORT)
    GE2DPoint(float x, float y);                        // as below, for this one
#else
    GE2DPoint(float x, float y)
    {
        SPEND(1, -x);                                   // for the inliner: it cost more than what it leaves
        mX = x;
        mY = y;
    }
#endif
    GE2DPoint(S32 x, S32 y) { mX = (float)x; mY = (float)y; }
#if defined(GE2DPOINT_COPY_IMPORTED) && !defined(PORT)
    // some of the game's files call lle's: they define this before they include it
    GE2DPoint(const GE2DPoint &other);
#else
    GE2DPoint(const GE2DPoint &other) { mX = other.mX; mY = other.mY; }
#endif
    ~GE2DPoint() {}

    GE2DPoint &operator=(const GE2DPoint &other) { mX = other.mX; mY = other.mY; return *this; }
    GE2DPoint &operator+=(const GE2DPoint &other) { mX += other.mX; mY += other.mY; return *this; }
    GE2DPoint &operator-=(const GE2DPoint &other) { mX -= other.mX; mY -= other.mY; return *this; }
    bool operator==(const GE2DPoint &other) const { return mX == other.mX && mY == other.mY; }
    bool operator!=(const GE2DPoint &other) const { return mX != other.mX || mY != other.mY; }

    void Clear() { mX = 0.0f; mY = 0.0f; }
    void SetX(float x) { mX = x; }
    void SetX(S32 x) { mX = (float)x; }
    void SetY(float y) { mY = y; }
    void SetY(S32 y) { mY = (float)y; }
    void SetXY(float x, float y) { mX = x; mY = y; }
    void SetToMiddle(S32 x, S32 y) { mX = x + 0.5f; mY = y + 0.5f; }    // of a tile (our name)
    float GetX() const { return mX; }
    float GetY() const { return mY; }

    float DistanceTo(const GE2DPoint &other) const
    {
        return UMFastMath::Sqrt((mX - other.mX) * (mX - other.mX) + (mY - other.mY) * (mY - other.mY));
    }
    float DistanceToSquared(const GE2DPoint &other) const
    {
        return (mX - other.mX) * (mX - other.mX) + (mY - other.mY) * (mY - other.mY);
    }
    // twice the signed area of the triangle: which side of the line from this
    // point to end the point is on
    float GetDirection(const GE2DPoint &point, const GE2DPoint &end) const
    {
        return (point.mX - end.GetX()) * (end.GetY() - mY) - (end.GetX() - mX) * (point.mY - end.GetY());
    }

    // adds the points every step on the way to end, then end itself
    void InterpolateTo(const GE2DPoint &end, float step, std::vector<GE2DPoint> &points) const;
    void RotatePoint(float angle, const GE2DPoint &center);
    void RotatePoint(float angle, const GE2DPoint &center, GE2DPoint &result) const;

    S32 Load(FSFile &file);
    S32 Save(FSFile &file);

private:
    friend class GE3DPoint;             // Get2DPoint

    float mX;
    float mY;

    static const UString sPointCoordXStringID;
    static const UString sPointCoordYStringID;
    static const UString sPointCoordZStringID;
};

ASSERT_SIZE(GE2DPoint, 8);

#endif
