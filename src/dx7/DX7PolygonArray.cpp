// DX7PolygonArray: triangles as Direct3D takes them.
#include <vector>       // the array forms of new and delete; before the class, whose destructor for arrays uses it

#include "DX7PolygonArray.h"

DX7PolygonArray::DX7PolygonArray(U32 size)
{
    mIndices = new U16[size * 3];
    mSize = size;
    mIndexCount = size * 3;
}

DX7PolygonArray::~DX7PolygonArray()
{
    delete[] mIndices;
}

U32 DX7PolygonArray::GetSize() const
{
    return mSize;
}

U32 DX7PolygonArray::GetVertexIndex1(U32 index) const
{
    return mIndices[index * 3];
}

U32 DX7PolygonArray::GetVertexIndex2(U32 index) const
{
    return mIndices[index * 3 + 1];
}

U32 DX7PolygonArray::GetVertexIndex3(U32 index) const
{
    return mIndices[index * 3 + 2];
}

void DX7PolygonArray::SetVertexIndex1(U32 index, U32 vertex)
{
    mIndices[index * 3] = (U16)vertex;
}

void DX7PolygonArray::SetVertexIndex2(U32 index, U32 vertex)
{
    mIndices[index * 3 + 1] = (U16)vertex;
}

void DX7PolygonArray::SetVertexIndex3(U32 index, U32 vertex)
{
    mIndices[index * 3 + 2] = (U16)vertex;
}

void DX7PolygonArray::SetVertexIndices(U32 index, U32 vertex1, U32 vertex2, U32 vertex3)
{
    mIndices[index * 3] = (U16)vertex1;
    mIndices[index * 3 + 1] = (U16)vertex2;
    mIndices[index * 3 + 2] = (U16)vertex3;
}

U32 DX7PolygonArray::SizeOf() const
{
    return mIndexCount * sizeof(U16) + 12;                  // the object has 16
}
