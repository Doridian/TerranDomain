// DX7StdColorVertexArray: vertices with a point, a normal and texture coordinates,
// and a colour with an opacity.
#ifndef DX7_DX7STDCOLORVERTEXARRAY_H
#define DX7_DX7STDCOLORVERTEXARRAY_H

#include "DX7Api.h"
#include "DX7Vertex.h"

#include "../lle/GEVertexArray.h"

class DX7_API DX7StdColorVertexArray : public GEVertexArray {
    friend class DX7Rasterizer;

public:
    DX7StdColorVertexArray(U32 size);
    virtual ~DX7StdColorVertexArray();

    virtual void CopyFrom(const GEVertexArray &other);
    virtual void GetColor(GEColor &color, U32 index) const;
    virtual void GetNormal(GEVector &normal, U32 index) const;
    virtual float GetOpacity(U32 index) const;
    virtual void GetPoint(GE3DPoint &point, U32 index) const;
    virtual U32 GetSize() const;
    virtual void GetTextureCoordinate(GETextureCoordinate &coordinate, U32 index) const;
    virtual U32 GetType() const;
    virtual void SetColor(const GEColor &color, U32 index);
    virtual void SetNormal(const GEVector &normal, U32 index);
    virtual void SetOpacity(float opacity, U32 index);
    virtual void SetPoint(const GE3DPoint &point, U32 index);
    virtual void SetTextureCoordinate(const GETextureCoordinate &coordinate, U32 index);
    virtual void SetVertex(const GEColor &color, const GE3DPoint &point, const GEVector &normal,
                           const GETextureCoordinate &coordinate, float opacity, U32 index);
    virtual U32 SizeOf() const;

private:
    D3DVERTEX_STD_COLOR *mVertices;
    U32 mSize;
};

ASSERT_SIZE(DX7StdColorVertexArray, 0xc);

#endif
