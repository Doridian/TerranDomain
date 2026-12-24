// GE3DPlane: a plane in space, a point and a normal (lle's exports).
#ifndef LLE_GE3DPLANE_H
#define LLE_GE3DPLANE_H

#include "GE3DLine.h"

class LLE_API GE3DPlane {
public:
    GE3DPlane() { mNormal.SetZ(1.0f); }
    GE3DPlane(const GE3DPoint &point, const GEVector &normal) { mPoint = point; mNormal = normal; }
    GE3DPlane(const GE3DPoint &first, const GE3DPoint &second, const GE3DPoint &third) { Define(first, second, third); }
    ~GE3DPlane() {}

    GE3DPlane &operator=(const GE3DPlane &other)
    {
        mPoint = other.mPoint;
        mNormal = other.mNormal;
        return *this;
    }

    void Define(const GE3DPoint &point, const GEVector &normal) { mPoint = point; mNormal = normal; }
    void Define(const GE3DPoint &first, const GE3DPoint &second, const GE3DPoint &third);
    const GE3DPoint &GetPoint() const { return mPoint; }
    const GEVector &GetNormal() const { return mNormal; }

    bool Intersects(const GE3DPlane &other, GE3DLine &line) const;
    bool IsPointAbovePlane(const GE3DPoint &point) const;
    bool IsPointBelowPlane(const GE3DPoint &point) const;
    bool IsPointOnOrAbovePlane(const GE3DPoint &point) const;
    bool IsPointOnOrBelowPlane(const GE3DPoint &point) const;
    bool IsPointOnPlane(const GE3DPoint &point) const;

    S32 Load(FSFile &file);
    S32 Save(FSFile &file);

private:
    GE3DPoint mPoint;
    GEVector mNormal;
};

ASSERT_SIZE(GE3DPlane, 24);

#endif
