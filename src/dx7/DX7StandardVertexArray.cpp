// DX7StandardVertexArray: vertices with a point, a normal and texture coordinates.
#include "DX7StandardVertexArray.h"

#include <string.h>

DX7StandardVertexArray::DX7StandardVertexArray(U32 size)
{
    mVertices = new D3DVERTEX[size];
    mSize = size;
}

DX7StandardVertexArray::~DX7StandardVertexArray()
{
    delete[] mVertices;
}

void DX7StandardVertexArray::CopyFrom(const GEVertexArray &other)
{
    const DX7StandardVertexArray &from = (const DX7StandardVertexArray &)other;
    U32 count = mSize;
    if (count >= from.mSize)
        count = from.mSize;
    memcpy(mVertices, from.mVertices, count * sizeof(*mVertices));
}

void DX7StandardVertexArray::GetColor(GEColor &color, U32 index) const
{
    color.SetRed(1.0f);
    color.SetGreen(1.0f);
    color.SetBlue(1.0f);
}

void DX7StandardVertexArray::GetNormal(GEVector &normal, U32 index) const
{
    normal.SetX(mVertices[index].nx);
    normal.SetY(mVertices[index].ny);
    normal.SetZ(mVertices[index].nz);
}

float DX7StandardVertexArray::GetOpacity(U32 index) const
{
    return 1.0f;
}

void DX7StandardVertexArray::GetPoint(GE3DPoint &point, U32 index) const
{
    point.SetX(mVertices[index].x);
    point.SetY(mVertices[index].y);
    point.SetZ(mVertices[index].z);
}

U32 DX7StandardVertexArray::GetSize() const
{
    return mSize;
}

void DX7StandardVertexArray::GetTextureCoordinate(GETextureCoordinate &coordinate, U32 index) const
{
    coordinate.SetU(mVertices[index].tu);
    coordinate.SetV(mVertices[index].tv);
}

U32 DX7StandardVertexArray::GetType() const
{
    return kVertexArrayStandard;
}

void DX7StandardVertexArray::SetColor(const GEColor &color, U32 index)
{
}

void DX7StandardVertexArray::SetNormal(const GEVector &normal, U32 index)
{
    mVertices[index].nx = normal.GetX();
    mVertices[index].ny = normal.GetY();
    mVertices[index].nz = normal.GetZ();
}

void DX7StandardVertexArray::SetOpacity(float opacity, U32 index)
{
}

void DX7StandardVertexArray::SetPoint(const GE3DPoint &point, U32 index)
{
    mVertices[index].x = point.GetX();
    mVertices[index].y = point.GetY();
    mVertices[index].z = point.GetZ();
}

void DX7StandardVertexArray::SetTextureCoordinate(const GETextureCoordinate &coordinate, U32 index)
{
    mVertices[index].tu = coordinate.GetU();
    mVertices[index].tv = coordinate.GetV();
}

void DX7StandardVertexArray::SetVertex(const GEColor &color, const GE3DPoint &point, const GEVector &normal,
                      const GETextureCoordinate &coordinate, float opacity, U32 index)
{
    D3DVERTEX &vertex = mVertices[index];
    vertex.x = point.GetX();
    vertex.y = point.GetY();
    vertex.z = point.GetZ();
    vertex.nx = normal.GetX();
    vertex.ny = normal.GetY();
    vertex.nz = normal.GetZ();
    vertex.tu = coordinate.GetU();
    vertex.tv = coordinate.GetV();
}

U32 DX7StandardVertexArray::SizeOf() const
{
    return 8 + mSize * sizeof(*mVertices);
}
