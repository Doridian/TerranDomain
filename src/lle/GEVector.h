// The engine's points and vectors: GE2DPoint, GEVector (lle's exports).
#ifndef LLE_GEVECTOR_H
#define LLE_GEVECTOR_H

#include "LLEApi.h"

#include <math.h>

class LLE_API GE2DPoint {
public:
    GE2DPoint() { mX = 0.0f; mY = 0.0f; }
    GE2DPoint(float x, float y) { mX = x; mY = y; }
    GE2DPoint(S32 x, S32 y) { mX = (float)x; mY = (float)y; }

    GE2DPoint &operator+=(const GE2DPoint &other) { mX += other.mX; mY += other.mY; return *this; }
    GE2DPoint &operator-=(const GE2DPoint &other) { mX -= other.mX; mY -= other.mY; return *this; }
    bool operator==(const GE2DPoint &other) const { return mX == other.mX && mY == other.mY; }

    void Clear() { mX = 0.0f; mY = 0.0f; }
    void SetX(float x) { mX = x; }
    void SetXY(float x, float y) { mX = x; mY = y; }
    float GetX() const { return mX; }
    float GetY() const { return mY; }

    // an equivalent, not a match: the original's drops the squares' terms from
    // the FPU's stack before it stores the sum for sqrt, ours after
    float DistanceTo(const GE2DPoint &other) const
    {
        return (float)sqrt((mX - other.mX) * (mX - other.mX) + (mY - other.mY) * (mY - other.mY));
    }
    float DistanceToSquared(const GE2DPoint &other) const
    {
        return (mX - other.mX) * (mX - other.mX) + (mY - other.mY) * (mY - other.mY);
    }

private:
    float mX;
    float mY;
};

class LLE_API GEVector {
public:
    GEVector(float x, float y, float z) { mX = x; mY = y; mZ = z; }
    GEVector(const GEVector &other) { mX = other.mX; mY = other.mY; mZ = other.mZ; }

    GEVector &operator=(const GEVector &other) { mX = other.mX; mY = other.mY; mZ = other.mZ; return *this; }
    GEVector &operator+=(const GEVector &other) { mX += other.mX; mY += other.mY; mZ += other.mZ; return *this; }
    GEVector &operator-=(const GEVector &other) { mX -= other.mX; mY -= other.mY; mZ -= other.mZ; return *this; }
    GEVector operator-() const { return GEVector(-mX, -mY, -mZ); }
    bool operator==(const GEVector &other) const { return mX == other.mX && mY == other.mY && mZ == other.mZ; }

    void Add(const GEVector &other, GEVector &result) const
    {
        result.mX = mX + other.mX;
        result.mY = mY + other.mY;
        result.mZ = mZ + other.mZ;
    }
    void Subtract(const GEVector &other, GEVector &result) const
    {
        result.mX = mX - other.mX;
        result.mY = mY - other.mY;
        result.mZ = mZ - other.mZ;
    }
    void Scale(float factor, GEVector &result) const
    {
        result.mX = factor * mX;
        result.mY = factor * mY;
        result.mZ = factor * mZ;
    }
    void CrossProduct(const GEVector &other, GEVector &result) const
    {
        result.mX = mY * other.mZ - mZ * other.mY;
        result.mY = mZ * other.mX - mX * other.mZ;
        result.mZ = mX * other.mY - mY * other.mX;
    }
    float DotProduct(const GEVector &other) const { return mX * other.mX + mY * other.mY + mZ * other.mZ; }

    // an equivalent, for GE2DPoint::DistanceTo's reason
    float GetMagnitude() const { return (float)sqrt(GetMagnitudeSquared()); }
    float GetMagnitudeSquared() const { return mX * mX + mY * mY + mZ * mZ; }
    void Normalize();

    float GetX() const { return mX; }
    float GetY() const { return mY; }
    float GetZ() const { return mZ; }
    void SetX(float x) { mX = x; }
    void SetZ(float z) { mZ = z; }

private:
    float mX;
    float mY;
    float mZ;
};

inline void GEVector::Normalize()
{
    float magnitude = GetMagnitude();
    if (magnitude < -0.0001f || magnitude > 0.0001f) {
        float scale = 1.0f / magnitude;
        mX *= scale;
        mY *= scale;
        mZ *= scale;
    } else {
        mX = 0.0f;
        mY = 0.0f;
        mZ = 0.0f;
    }
}

#endif
