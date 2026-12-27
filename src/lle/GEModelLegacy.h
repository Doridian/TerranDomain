// GEModelLegacy.cpp's own structures.
#ifndef GEMODELLEGACY_H
#define GEMODELLEGACY_H

#include "../common/Types.h"
#include "GETextureCoordinate.h"
#include "UString.h"

#include <vector>

// What ConvertLegacyModel works with; all names are ours
struct NewVertex {              // one more for a vertex that has other texture coordinates in some triangles
    GETextureCoordinate mCoordinate;
    U32 mVertex;                // the old one
};

struct Corner {
    U32 mPolygon;
    U32 mCorner;
};

struct SplitVertex : public NewVertex {
    std::vector<Corner> mCorners;               // that have its coordinates
};

struct NewMaterial {
    UString mName;
    UString mTextureFilename;
    std::vector<U32> mPolygons;
    U32 mTextureIndex;
};

// A type of its own: the library's insert for these (lle:1002dc5b) is another than the one for
// vectors of U32 themselves (lle:10046308)
struct MaterialVertices {
    std::vector<U32> mVertices;
};

struct Triangle {
    U32 mVertices[3];
};

#endif
