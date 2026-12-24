// GEPolygonArray: triangles in the renderer's own memory, three vertices' numbers
// each (lle's exports). The renderer makes them (GERasterizer::
// CreatePolygonArray), and all others go through this.
#ifndef LLE_GEPOLYGONARRAY_H
#define LLE_GEPOLYGONARRAY_H

#include "LLEApi.h"
#include "../common/StaticAssert.h"

class LLE_API GEPolygonArray {
public:
    GEPolygonArray();
    virtual ~GEPolygonArray();

    virtual U32 GetSize() const = 0;                // in triangles
    // the vertices are 16 bits wide in dx7's
    virtual U32 GetVertexIndex1(U32 index) const = 0;
    virtual U32 GetVertexIndex2(U32 index) const = 0;
    virtual U32 GetVertexIndex3(U32 index) const = 0;
    virtual void SetVertexIndex1(U32 index, U32 vertex) = 0;
    virtual void SetVertexIndex2(U32 index, U32 vertex) = 0;
    virtual void SetVertexIndex3(U32 index, U32 vertex) = 0;
    virtual void SetVertexIndices(U32 index, U32 vertex1, U32 vertex2, U32 vertex3) = 0;
    virtual U32 SizeOf() const = 0;                 // in bytes, with the triangles
};

ASSERT_SIZE(GEPolygonArray, 4);

#endif
