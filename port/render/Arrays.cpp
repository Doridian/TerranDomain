#include "Arrays.h"

#include "../../src/lle/UFloat.h"

#include <algorithm>

static const float kColorScale = 1.0f / 255.0f;

RenderVertices::RenderVertices(U32 type, U32 size) : mType(type), mVertices(size)
{
    for (U32 i = 0; i < size; i++)
        mVertices[i].mColor = 0xffffffff;
}

void RenderVertices::CopyFrom(const GEVertexArray &other)
{
    const std::vector<RenderVertex> &from = ((const RenderVertices &)other).mVertices;
    std::copy(from.begin(), from.begin() + (from.size() < mVertices.size() ? from.size() : mVertices.size()), mVertices.begin());
}

void RenderVertices::GetColor(GEColor &color, U32 index) const
{
    U32 value = mVertices[index].mColor;
    color.SetRed((value >> 16 & 0xff) * kColorScale);
    color.SetGreen((value >> 8 & 0xff) * kColorScale);
    color.SetBlue((value & 0xff) * kColorScale);
}

void RenderVertices::GetNormal(GEVector &normal, U32 index) const
{
    normal.SetX(mVertices[index].mNormalX);
    normal.SetY(mVertices[index].mNormalY);
    normal.SetZ(mVertices[index].mNormalZ);
}

float RenderVertices::GetOpacity(U32 index) const { return (mVertices[index].mColor >> 24) * kColorScale; }

void RenderVertices::GetPoint(GE3DPoint &point, U32 index) const
{
    point.SetX(mVertices[index].mX);
    point.SetY(mVertices[index].mY);
    point.SetZ(mVertices[index].mZ);
}

void RenderVertices::GetTextureCoordinate(GETextureCoordinate &coordinate, U32 index) const
{
    coordinate.SetU(mVertices[index].mU);
    coordinate.SetV(mVertices[index].mV);
}

void RenderVertices::SetColor(const GEColor &color, U32 index)
{
    if (mType != kVertexArrayColored)
        return;
    S32 red = URound(color.GetRed() * 255.0f);
    S32 green = URound(color.GetGreen() * 255.0f);
    S32 blue = URound(color.GetBlue() * 255.0f);
    mVertices[index].mColor = (mVertices[index].mColor & 0xff000000) | red << 16 | green << 8 | blue;
}

void RenderVertices::SetNormal(const GEVector &normal, U32 index)
{
    mVertices[index].mNormalX = normal.GetX();
    mVertices[index].mNormalY = normal.GetY();
    mVertices[index].mNormalZ = normal.GetZ();
}

void RenderVertices::SetOpacity(float opacity, U32 index)
{
    if (mType == kVertexArrayColored)
        mVertices[index].mColor = (mVertices[index].mColor & 0xffffff) | (U32)URound(opacity * 255.0f) << 24;
}

void RenderVertices::SetPoint(const GE3DPoint &point, U32 index)
{
    mVertices[index].mX = point.GetX();
    mVertices[index].mY = point.GetY();
    mVertices[index].mZ = point.GetZ();
}

void RenderVertices::SetTextureCoordinate(const GETextureCoordinate &coordinate, U32 index)
{
    mVertices[index].mU = coordinate.GetU();
    mVertices[index].mV = coordinate.GetV();
}

void RenderVertices::SetVertex(const GEColor &color, const GE3DPoint &point, const GEVector &normal,
                               const GETextureCoordinate &coordinate, float opacity, U32 index)
{
    SetPoint(point, index);
    SetNormal(normal, index);
    SetColor(color, index);
    SetOpacity(opacity, index);
    SetTextureCoordinate(coordinate, index);
}

void RenderPolygons::SetVertexIndices(U32 index, U32 vertex1, U32 vertex2, U32 vertex3)
{
    mIndices[index * 3] = (U16)vertex1;
    mIndices[index * 3 + 1] = (U16)vertex2;
    mIndices[index * 3 + 2] = (U16)vertex3;
}
