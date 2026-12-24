// GEPolygonGroup: some of the triangles, under a name (lle's exports).
#ifndef LLE_GEPOLYGONGROUP_H
#define LLE_GEPOLYGONGROUP_H

#include "UString.h"

#include <vector>

class GEPolygon;

class LLE_API GEPolygonGroup {
public:
    GEPolygonGroup() : mName(32) {}
    GEPolygonGroup(const UString &name) : mName(32) { mName = name; }
    ~GEPolygonGroup() {}

    void AddPolygon(GEPolygon *polygon) { mPolygons.push_back(polygon); }
    bool Contains(GEPolygon *polygon)
    {
        bool result = false;
        for (U32 i = 0; i < mPolygons.size(); i++) {
            if (mPolygons[i] == polygon) {
                result = true;
                break;
            }
        }
        return result;
    }
    const UString &GetName() const { return mName; }
    GEPolygon *GetPolygon(U32 index) const { return mPolygons[index]; }
    U32 GetPolygonCount() const { return mPolygons.size(); }
    void SetName(const UString &name) { mName = name; }

private:
    std::vector<GEPolygon *> mPolygons;
    UString mName;
};

ASSERT_SIZE(GEPolygonGroup, 0x20);

#endif
