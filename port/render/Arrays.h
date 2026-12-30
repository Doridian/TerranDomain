// The renderer's vertices and triangles: plain memory that it can hand to the graphics card as it is.
#ifndef TD_RENDER_ARRAYS_H
#define TD_RENDER_ARRAYS_H

#include "../../src/lle/GEPolygonArray.h"
#include "../../src/lle/GEVertexArray.h"

#include <vector>

struct RenderVertex {
    float mX, mY, mZ;
    float mNormalX, mNormalY, mNormalZ;
    U32 mColor;                 // alpha, red, green and blue from the highest byte
    float mU, mV;
};

class RenderVertices : public GEVertexArray {
public:
    RenderVertices(U32 type, U32 size);

    virtual void CopyFrom(const GEVertexArray &other);
    virtual void GetColor(GEColor &color, U32 index) const;
    virtual void GetNormal(GEVector &normal, U32 index) const;
    virtual float GetOpacity(U32 index) const;
    virtual void GetPoint(GE3DPoint &point, U32 index) const;
    virtual U32 GetSize() const { return (U32)mVertices.size(); }
    virtual void GetTextureCoordinate(GETextureCoordinate &coordinate, U32 index) const;
    virtual U32 GetType() const { return mType; }
    virtual void SetColor(const GEColor &color, U32 index);
    virtual void SetNormal(const GEVector &normal, U32 index);
    virtual void SetOpacity(float opacity, U32 index);
    virtual void SetPoint(const GE3DPoint &point, U32 index);
    virtual void SetTextureCoordinate(const GETextureCoordinate &coordinate, U32 index);
    virtual void SetVertex(const GEColor &color, const GE3DPoint &point, const GEVector &normal,
                           const GETextureCoordinate &coordinate, float opacity, U32 index);
    virtual U32 SizeOf() const { return (U32)(sizeof(*this) + mVertices.size() * sizeof(RenderVertex)); }

    const RenderVertex *GetVertices() const { return mVertices.data(); }

private:
    U32 mType;                  // a standard one's vertices stay white and opaque
    std::vector<RenderVertex> mVertices;
};

class RenderPolygons : public GEPolygonArray {
public:
    RenderPolygons(U32 size) : mIndices(size * 3) {}

    virtual U32 GetSize() const { return (U32)mIndices.size() / 3; }
    virtual U32 GetVertexIndex1(U32 index) const { return mIndices[index * 3]; }
    virtual U32 GetVertexIndex2(U32 index) const { return mIndices[index * 3 + 1]; }
    virtual U32 GetVertexIndex3(U32 index) const { return mIndices[index * 3 + 2]; }
    virtual void SetVertexIndex1(U32 index, U32 vertex) { mIndices[index * 3] = (U16)vertex; }
    virtual void SetVertexIndex2(U32 index, U32 vertex) { mIndices[index * 3 + 1] = (U16)vertex; }
    virtual void SetVertexIndex3(U32 index, U32 vertex) { mIndices[index * 3 + 2] = (U16)vertex; }
    virtual void SetVertexIndices(U32 index, U32 vertex1, U32 vertex2, U32 vertex3);
    virtual U32 SizeOf() const { return (U32)(sizeof(*this) + mIndices.size() * sizeof(U16)); }

    const U16 *GetIndices() const { return mIndices.data(); }

private:
    std::vector<U16> mIndices;
};

#endif
