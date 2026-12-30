// DX7StdColorVertexArray: vertices with a point, a normal and texture coordinates,
// and a colour with an opacity.
#include "DX7StdColorVertexArray.h"

#include "../lle/UFloat.h"

#include <string.h>

DX7StdColorVertexArray::DX7StdColorVertexArray(U32 size)
{
    mVertices = new D3DVERTEX_STD_COLOR[size];
    mSize = size;
}

DX7StdColorVertexArray::~DX7StdColorVertexArray()
{
    delete[] mVertices;
}

void DX7StdColorVertexArray::CopyFrom(const GEVertexArray &other)
{
    const DX7StdColorVertexArray &from = (const DX7StdColorVertexArray &)other;
    U32 count = mSize;
    if (count >= from.mSize)
        count = from.mSize;
    memcpy(mVertices, from.mVertices, count * sizeof(*mVertices));
}

static const float COLOR_SCALE = 1.0f / 255.0f;

void DX7StdColorVertexArray::GetColor(GEColor &color, U32 index) const
{
    color.SetRed(((mVertices[index].color >> 16) & 0xff) * COLOR_SCALE);
    color.SetGreen(((mVertices[index].color >> 8) & 0xff) * COLOR_SCALE);
    color.SetBlue((mVertices[index].color & 0xff) * COLOR_SCALE);
}

void DX7StdColorVertexArray::GetNormal(GEVector &normal, U32 index) const
{
    normal.SetX(mVertices[index].nx);
    normal.SetY(mVertices[index].ny);
    normal.SetZ(mVertices[index].nz);
}

float DX7StdColorVertexArray::GetOpacity(U32 index) const
{
    return (mVertices[index].color >> 24) * (float)(1.0f / 255.0f);
}

void DX7StdColorVertexArray::GetPoint(GE3DPoint &point, U32 index) const
{
    point.SetX(mVertices[index].x);
    point.SetY(mVertices[index].y);
    point.SetZ(mVertices[index].z);
}

U32 DX7StdColorVertexArray::GetSize() const
{
    return mSize;
}

void DX7StdColorVertexArray::GetTextureCoordinate(GETextureCoordinate &coordinate, U32 index) const
{
    coordinate.SetU(mVertices[index].tu);
    coordinate.SetV(mVertices[index].tv);
}

U32 DX7StdColorVertexArray::GetType() const
{
    return kVertexArrayColored;
}

void DX7StdColorVertexArray::SetColor(const GEColor &color, U32 index)
{
    S32 red = URound(color.GetRed() * 255.0f);
    S32 green = URound(color.GetGreen() * 255.0f);
    S32 blue = URound(color.GetBlue() * 255.0f);
    mVertices[index].color = (mVertices[index].color & 0xff000000) | (((red << 8) | green) << 8) | blue;
}

void DX7StdColorVertexArray::SetNormal(const GEVector &normal, U32 index)
{
    mVertices[index].nx = normal.GetX();
    mVertices[index].ny = normal.GetY();
    mVertices[index].nz = normal.GetZ();
}

void DX7StdColorVertexArray::SetOpacity(float opacity, U32 index)
{
    mVertices[index].color = (mVertices[index].color & 0xffffff) | (URound(opacity * 255.0f) << 24);
}

void DX7StdColorVertexArray::SetPoint(const GE3DPoint &point, U32 index)
{
    mVertices[index].x = point.GetX();
    mVertices[index].y = point.GetY();
    mVertices[index].z = point.GetZ();
}

void DX7StdColorVertexArray::SetTextureCoordinate(const GETextureCoordinate &coordinate, U32 index)
{
    mVertices[index].tu = coordinate.GetU();
    mVertices[index].tv = coordinate.GetV();
}

void DX7StdColorVertexArray::SetVertex(const GEColor &color, const GE3DPoint &point, const GEVector &normal,
                      const GETextureCoordinate &coordinate, float opacity, U32 index)
{
    D3DVERTEX_STD_COLOR &vertex = mVertices[index];
    vertex.x = point.GetX();
    vertex.y = point.GetY();
    vertex.z = point.GetZ();
    vertex.nx = normal.GetX();
    vertex.ny = normal.GetY();
    vertex.nz = normal.GetZ();
    S32 alpha = URound(opacity * 255.0f);
    S32 red = URound(color.GetRed() * 255.0f);
    S32 green = URound(color.GetGreen() * 255.0f);
    S32 blue = URound(color.GetBlue() * 255.0f);
    vertex.color = (((((alpha << 8) | red) << 8) | green) << 8) | blue;
    vertex.tu = coordinate.GetU();
    vertex.tv = coordinate.GetV();
}

U32 DX7StdColorVertexArray::SizeOf() const
{
    return 8 + mSize * sizeof(*mVertices);
}
