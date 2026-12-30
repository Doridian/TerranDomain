// GEVector: a direction in space (lle's exports).
#ifndef LLE_GEVECTOR_H
#define LLE_GEVECTOR_H

#include "LLEApi.h"
#include "UMath.h"
#include "../common/StaticAssert.h"

class FSFile;
class GE3DPlane;
class UString;

class LLE_API GEVector {
public:
    GEVector() { mX = 0.0f; mY = 0.0f; mZ = 0.0f; }
    GEVector(float x, float y, float z) { mX = x; mY = y; mZ = z; }
    GEVector(const GEVector &other) { mX = other.mX; mY = other.mY; mZ = other.mZ; }
    ~GEVector() {}

    GEVector &operator=(const GEVector &other) { mX = other.mX; mY = other.mY; mZ = other.mZ; return *this; }
    GEVector &operator+=(const GEVector &other) { mX += other.mX; mY += other.mY; mZ += other.mZ; return *this; }
    GEVector &operator-=(const GEVector &other) { mX -= other.mX; mY -= other.mY; mZ -= other.mZ; return *this; }
    GEVector operator-() const { GEVector result(-mX, -mY, -mZ); return result; }
    bool operator==(const GEVector &other) const { return mX == other.mX && mY == other.mY && mZ == other.mZ; }
    bool operator!=(const GEVector &other) const { return mX != other.mX || mY != other.mY || mZ != other.mZ; }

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
#ifdef PORT
    // in the order that VC6 adds them in
    KEPT DotProduct(const GEVector &other) const { return mZ * other.mZ + mY * other.mY + mX * other.mX; }
#else
    KEPT DotProduct(const GEVector &other) const { return mX * other.mX + mY * other.mY + mZ * other.mZ; }
#endif

    KEPT GetMagnitude() const { return UMFastMath::Sqrt(UM_SQUARE(mX) + UM_SQUARE(mY) + UM_SQUARE(mZ)); }
    KEPT GetMagnitudeSquared() const { float square = mX * mX + mY * mY + mZ * mZ; return square; }
    void Normalize();

    float GetX() const { return mX; }
    float GetY() const { return mY; }
    float GetZ() const { return mZ; }
    void SetX(float x) { mX = x; }
    void SetY(float y) { mY = y; }
    void SetZ(float z) { mZ = z; }

    // the nearest of the 10086 directions that models use for their normals: all
    // places of a 41 by 41 grid on each side of a cube
    GEVector *GetQuantizedVersion() const;

    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;
    // as the index of such a direction. (0, 0, 0) has none that's loaded again
    static S32 LoadQuantizedIndex(FSFile &file, GEVector *&vector);
    S32 SaveQuantizedIndex(FSFile &file) const;

private:
    struct QuantizedVectorArray;

    float mX;
    float mY;
    float mZ;

    static const UString sVectorXStringID;
    static const UString sVectorYStringID;
    static const UString sVectorZStringID;
    static const UString sQuantizedVectorIndexStringID;
    static QuantizedVectorArray sQuantizedVectorArray;
};

ASSERT_SIZE(GEVector, 12);

inline void GEVector::Normalize()
{
    KEPT magnitude = GetMagnitude();
    if (magnitude < -0.0001f || magnitude > 0.0001f) {
        KEPT scale = 1.0f / magnitude;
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
