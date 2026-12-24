// GEQuaternion: a turn as a unit quaternion (lle's exports).
#ifndef LLE_GEQUATERNION_H
#define LLE_GEQUATERNION_H

#include "GETransformation.h"

class LLE_API GEQuaternion {
public:
    GEQuaternion() { mW = 1.0f; mX = 0.0f; mY = 0.0f; mZ = 0.0f; }
    GEQuaternion(const GEQuaternion &other) { mW = other.mW; mX = other.mX; mY = other.mY; mZ = other.mZ; }
    GEQuaternion(const GETransformation &transformation) { ConvertFrom(transformation); }
    ~GEQuaternion() {}

    GEQuaternion &operator=(const GEQuaternion &other)
    {
        mW = other.mW;
        mX = other.mX;
        mY = other.mY;
        mZ = other.mZ;
        return *this;
    }
    bool operator==(const GEQuaternion &other) const
    {
        return mW == other.mW && mX == other.mX && mY == other.mY && mZ == other.mZ;
    }
    bool operator!=(const GEQuaternion &other) const
    {
        return mW != other.mW || mX != other.mX || mY != other.mY || mZ != other.mZ;
    }
    GEQuaternion &operator+=(const GEQuaternion &other)
    {
        mW += other.mW;
        mX += other.mX;
        mY += other.mY;
        mZ += other.mZ;
        return *this;
    }

    float GetX() const { return mX; }
    float GetY() const { return mY; }
    float GetZ() const { return mZ; }
    float GetW() const { return mW; }

    void ConvertFrom(const GETransformation &transformation);
    void ConvertTo(GETransformation &transformation) const;     // without a position
    void Normalize();
    // from this one (0) to another one (1), the short way round
    void Slerp(const GEQuaternion &to, float at, GEQuaternion &result) const;

private:
    float mX;
    float mY;
    float mZ;
    float mW;
};

ASSERT_SIZE(GEQuaternion, 16);

#endif
