// DX7PolygonArray: triangles as Direct3D takes them.
#ifndef DX7_DX7POLYGONARRAY_H
#define DX7_DX7POLYGONARRAY_H

#include "DX7Api.h"

#include "../lle/GEPolygonArray.h"

class DX7_API DX7PolygonArray : public GEPolygonArray {
    friend class DX7Rasterizer;

public:
    DX7PolygonArray(U32 size);
    virtual ~DX7PolygonArray();

    virtual U32 GetSize() const;
    virtual U32 GetVertexIndex1(U32 index) const;
    virtual U32 GetVertexIndex2(U32 index) const;
    virtual U32 GetVertexIndex3(U32 index) const;
    virtual void SetVertexIndex1(U32 index, U32 vertex);
    virtual void SetVertexIndex2(U32 index, U32 vertex);
    virtual void SetVertexIndex3(U32 index, U32 vertex);
    virtual void SetVertexIndices(U32 index, U32 vertex1, U32 vertex2, U32 vertex3);
    virtual U32 SizeOf() const;

private:
    U16 *mIndices;
    U32 mIndexCount;
    U32 mSize;
};

ASSERT_SIZE(DX7PolygonArray, 0x10);

#endif
