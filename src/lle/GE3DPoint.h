// GE3DPoint: a point in space (lle's exports).
#ifndef LLE_GE3DPOINT_H
#define LLE_GE3DPOINT_H

#include "GE2DPoint.h"
#include "GEVector.h"

class ESChecksum;
class GETransformation;

class LLE_API GE3DPoint {
public:
    GE3DPoint() { mX = 0.0f; mY = 0.0f; mZ = 0.0f; }
#if defined(GE3DPOINT_XYZ_IMPORTED) && !defined(PORT)
    GE3DPoint(float x, float y, float z);                // as below, for this one
#else
    GE3DPoint(float x, float y, float z) { mX = x; mY = y; mZ = z; }
#endif
    GE3DPoint(const GETransformation &transformation);      // its position
    ~GE3DPoint() {}

#if defined(GE3DPOINT_ASSIGN_IMPORTED) && !defined(PORT)
    // some of the game's files call lle's: they define this before they include it
    GE3DPoint &operator=(const GE3DPoint &other);
    GE3DPoint &operator+=(const GE3DPoint &other);
#else
    GE3DPoint &operator=(const GE3DPoint &other) { mX = other.mX; mY = other.mY; mZ = other.mZ; return *this; }
#if defined(GE3DPOINT_ADD_IMPORTED) && !defined(PORT)
    GE3DPoint &operator+=(const GE3DPoint &other);      // and some only this one
#else
    GE3DPoint &operator+=(const GE3DPoint &other) { mX += other.mX; mY += other.mY; mZ += other.mZ; return *this; }
#endif
#endif
    GE3DPoint &operator+=(const GEVector &offset)
    {
        mX += offset.GetX();
        mY += offset.GetY();
        mZ += offset.GetZ();
        return *this;
    }
    GE3DPoint &operator-=(const GE3DPoint &other) { mX = mX - other.GetX(); mY = mY - other.GetY(); mZ = mZ - other.GetZ(); return *this; }
    GE3DPoint &operator-=(const GEVector &offset)
    {
        mX -= offset.GetX();
        mY -= offset.GetY();
        mZ -= offset.GetZ();
        return *this;
    }
    bool operator==(const GE2DPoint &other) const { return other.GetX() == mX && other.GetY() == mY; }
    bool operator==(const GE3DPoint &other) const { return mX == other.mX && mY == other.mY && mZ == other.mZ; }
    bool operator==(const GETransformation &transformation) const;
#if defined(GE3DPOINT_COMPARE_IMPORTED) && !defined(PORT)
    bool operator!=(const GE3DPoint &other) const;      // (EEUnitClass.cpp)
#else
    bool operator!=(const GE3DPoint &other) const { return mX != other.mX || mY != other.mY || mZ != other.mZ; }
#endif

    void Clear() { mX = 0.0f; mY = 0.0f; mZ = 0.0f; }
    void Add(const GEVector &offset, GE3DPoint &result) const
    {
        result.mX = mX + offset.GetX();
        result.mY = mY + offset.GetY();
        result.mZ = mZ + offset.GetZ();
    }
    void Subtract(const GEVector &offset, GE3DPoint &result) const
    {
        result.mX = mX - offset.GetX();
        result.mY = mY - offset.GetY();
        result.mZ = mZ - offset.GetZ();
    }
    void ComputeVectorTo(const GE3DPoint &other, GEVector &result) const
    {
        result.SetX(other.mX - mX);
        result.SetY(other.mY - mY);
        result.SetZ(other.mZ - mZ);
    }
    float DistanceTo(const GE3DPoint &other) const
    {
        return UMFastMath::Sqrt((mX - other.mX) * (mX - other.mX) + (mY - other.mY) * (mY - other.mY)
                                + (mZ - other.mZ) * (mZ - other.mZ));
    }
    float DistanceToSquared(const GE3DPoint &other) const
    {
        return (mX - other.mX) * (mX - other.mX) + (mY - other.mY) * (mY - other.mY)
            + (mZ - other.mZ) * (mZ - other.mZ);
    }
    GE2DPoint Get2DPoint() const { return GE2DPoint(GetX(), GetY()); }
    void AssignTo(GE2DPoint &point) const { point.mX = GetX(); point.mY = GetY(); }     // the same by its getters (our name)
    void Get2DPoint(GE2DPoint &point) const { point.mX = mX; point.mY = mY; }    // (our name)

    // adds the points every step on the way to end, then end itself
    void InterpolateTo(const GE3DPoint &end, float step, std::vector<GE3DPoint> &points) const;

    void SetToMiddle(S32 x, S32 y) { mX = x + 0.5f; mY = y + 0.5f; }    // of a tile (our name)
    float GetX() const { return mX; }
    float GetY() const { return mY; }
    float GetZ() const { return mZ; }
    void SetX(float x) { mX = x; }
    void SetX(S32 x) { mX = (float)x; }
    void SetY(float y) { mY = y; }
    void SetY(S32 y) { mY = (float)y; }
    void SetZ(float z) { mZ = z; }
    void SetXY(float x, float y) { mX = x; mY = y; }
    void SetXYZ(float x, float y, float z) { mX = x; mY = y; mZ = z; }
    void Copy(const GE3DPoint &other) { mX = other.mX; mY = other.mY; mZ = other.mZ; }    // operator= inline (our name)

    void GetChecksum(ESChecksum &checksum) const {}
    S32 Load(FSFile &file);
    S32 Load(U32 version, U32 size, FSFile &file) { return Load(file); }
    S32 Save(FSFile &file) const;
    S32 Save(U32 version, U32 size, FSFile &file) const { return Save(file); }

private:
    float mX;
    float mY;
    float mZ;

    static const UString mPointXStringID;
    static const UString mPointYStringID;
    static const UString mPointZStringID;
};

ASSERT_SIZE(GE3DPoint, 12);

#endif
