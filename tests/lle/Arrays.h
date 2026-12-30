// The vertices and triangles of a model, kept in memory: what the renderers make
// for GEModel.
#ifndef TESTS_LLE_ARRAYS_H
#define TESTS_LLE_ARRAYS_H

#include "../../src/lle/GERasterizer.h"

// not only Vertex: src/ has one, whose constructor the linker would take for this one's, too
struct ArrayVertex {
    GEColor mColor;
    GE3DPoint mPoint;
    GEVector mNormal;
    GETextureCoordinate mCoordinate;
    float mOpacity;
};

class Vertices : public GEVertexArray {
public:
    Vertices(U32 type, U32 size) : mType(type), mSize(size) { mVertices = new ArrayVertex[size]; }
    virtual ~Vertices() { delete[] mVertices; }

    virtual void CopyFrom(const GEVertexArray &other)
    {
        for (U32 i = 0; i < mSize; i++)
            mVertices[i] = ((const Vertices &)other).mVertices[i];
    }
    virtual void GetColor(GEColor &color, U32 index) const { color = At(index).mColor; }
    virtual void GetNormal(GEVector &normal, U32 index) const { normal = At(index).mNormal; }
    virtual float GetOpacity(U32 index) const { return At(index).mOpacity; }
    virtual void GetPoint(GE3DPoint &point, U32 index) const { point = At(index).mPoint; }
    virtual U32 GetSize() const { return mSize; }
    virtual void GetTextureCoordinate(GETextureCoordinate &coordinate, U32 index) const
    {
        coordinate = At(index).mCoordinate;
    }
    virtual U32 GetType() const { return mType; }
    virtual void SetColor(const GEColor &color, U32 index) { At(index).mColor = color; }
    virtual void SetNormal(const GEVector &normal, U32 index) { At(index).mNormal = normal; }
    virtual void SetOpacity(float opacity, U32 index) { At(index).mOpacity = opacity; }
    virtual void SetPoint(const GE3DPoint &point, U32 index) { At(index).mPoint = point; }
    virtual void SetTextureCoordinate(const GETextureCoordinate &coordinate, U32 index)
    {
        At(index).mCoordinate = coordinate;
    }
    virtual void SetVertex(const GEColor &color, const GE3DPoint &point, const GEVector &normal,
                           const GETextureCoordinate &coordinate, float opacity, U32 index)
    {
        SetColor(color, index);
        SetPoint(point, index);
        SetNormal(normal, index);
        SetTextureCoordinate(coordinate, index);
        SetOpacity(opacity, index);
    }
    virtual U32 SizeOf() const { return sizeof(*this) + mSize * sizeof(ArrayVertex); }

    ArrayVertex &At(U32 index) const
    {
        if (index >= mSize)
            *(volatile int *)0x12345678 = 0;    // a test that fails
        return mVertices[index];
    }

    U32 mType;
    U32 mSize;
    ArrayVertex *mVertices;
};

class Polygons : public GEPolygonArray {
public:
    Polygons(U32 size) : mSize(size) { mVertices = new U32[size * 3]; }
    virtual ~Polygons() { delete[] mVertices; }

    virtual U32 GetSize() const { return mSize; }
    virtual U32 GetVertexIndex1(U32 index) const { return At(index)[0]; }
    virtual U32 GetVertexIndex2(U32 index) const { return At(index)[1]; }
    virtual U32 GetVertexIndex3(U32 index) const { return At(index)[2]; }
    virtual void SetVertexIndex1(U32 index, U32 vertex) { At(index)[0] = vertex; }
    virtual void SetVertexIndex2(U32 index, U32 vertex) { At(index)[1] = vertex; }
    virtual void SetVertexIndex3(U32 index, U32 vertex) { At(index)[2] = vertex; }
    virtual void SetVertexIndices(U32 index, U32 vertex1, U32 vertex2, U32 vertex3)
    {
        At(index)[0] = vertex1;
        At(index)[1] = vertex2;
        At(index)[2] = vertex3;
    }
    virtual U32 SizeOf() const { return sizeof(*this) + mSize * 12; }

    U32 *At(U32 index) const
    {
        if (index >= mSize)
            *(volatile int *)0x12345678 = 0;
        return mVertices + index * 3;
    }

    U32 mSize;
    U32 *mVertices;
};

#endif
