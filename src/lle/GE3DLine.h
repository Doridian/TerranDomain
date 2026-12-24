// GE3DLine: a line in space, a point and a direction (lle's exports). Where on
// it a point is, is a multiple of the direction, which needn't be 1 long.
#ifndef LLE_GE3DLINE_H
#define LLE_GE3DLINE_H

#include "GE3DPoint.h"

class GE3DPlane;

class LLE_API GE3DLine {
public:
    GE3DLine() : mDirection(1.0f, 0.0f, 0.0f) {}
    GE3DLine(const GE3DPoint &start, const GE3DPoint &end) { mStart = start; ComputeDirection(end); }
    GE3DLine(const GE3DPoint &start, const GEVector &direction) { mStart = start; mDirection = direction; }
    ~GE3DLine() {}

    GE3DLine &operator=(const GE3DLine &other)
    {
        mStart = other.mStart;
        mDirection = other.mDirection;
        return *this;
    }

    void Define(const GE3DPoint &start, const GE3DPoint &end) { mStart = start; ComputeDirection(end); }
    void Define(const GE3DPoint &start, const GEVector &direction) { mStart = start; mDirection = direction; }
    const GE3DPoint &GetStart() const { return mStart; }
    const GEVector &GetDirection() const { return mDirection; }
    void SetStart(const GE3DPoint &start) { mStart = start; }
    void SetDirection(const GEVector &direction) { mDirection = direction; }
    void GetPointAt(float at, GE3DPoint &point) const
    {
        point.SetX(mStart.GetX() + mDirection.GetX() * at);
        point.SetY(mStart.GetY() + mDirection.GetY() * at);
        point.SetZ(mStart.GetZ() + mDirection.GetZ() * at);
    }

    // a sphere; the nearer of the two places, whichever its sign
    bool Intersects(const GE3DPoint &center, float radius, float &at) const;
    bool Intersects(const GE3DLine &other, float &at, float &otherAt) const;
    bool IntersectsIn2D(const GE3DLine &other, float &at, float &otherAt) const;
    bool Intersects(const GE3DPlane &plane, float &at) const;
    bool SolveForX(float x, float &at) const;
    bool SolveForX(float x, float &at, GE3DPoint &point) const;
    bool SolveForY(float y, float &at) const;
    bool SolveForY(float y, float &at, GE3DPoint &point) const;
    bool SolveForZ(float z, float &at) const;
    bool SolveForZ(float z, float &at, GE3DPoint &point) const;

    S32 Load(FSFile &file);
    S32 Save(FSFile &file) const;

private:
    void ComputeDirection(const GE3DPoint &end)
    {
        mDirection.SetX(end.GetX() - mStart.GetX());
        mDirection.SetY(end.GetY() - mStart.GetY());
        mDirection.SetZ(end.GetZ() - mStart.GetZ());
    }

    GE3DPoint mStart;
    GEVector mDirection;
};

ASSERT_SIZE(GE3DLine, 24);

#endif
