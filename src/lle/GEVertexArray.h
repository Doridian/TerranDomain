// GEVertexArray: vertices in the renderer's own memory and layout (lle's
// exports). The renderer makes them (GERasterizer::CreateVertexArray), and all
// others go through this: slots are fixed, the port's renderer implements them.
#ifndef LLE_GEVERTEXARRAY_H
#define LLE_GEVERTEXARRAY_H

#include "GE3DPoint.h"
#include "GEColor.h"
#include "GETextureCoordinate.h"

// what CreateVertexArray takes and GetType gives; the names are ours
enum {
    kVertexArrayStandard = 0,       // no colour of its own: white, opaque, and setting them does nothing
    kVertexArrayColored = 1         // with colour and opacity
};

class LLE_API GEVertexArray {
public:
    GEVertexArray();
    virtual ~GEVertexArray();

    // of the same type and size; the renderer doesn't look
    virtual void CopyFrom(const GEVertexArray &other) = 0;
    virtual void GetColor(GEColor &color, U32 index) const = 0;
    virtual void GetNormal(GEVector &normal, U32 index) const = 0;
    virtual float GetOpacity(U32 index) const = 0;
    virtual void GetPoint(GE3DPoint &point, U32 index) const = 0;
    virtual U32 GetSize() const = 0;
    virtual void GetTextureCoordinate(GETextureCoordinate &coordinate, U32 index) const = 0;
    virtual U32 GetType() const = 0;
    virtual void SetColor(const GEColor &color, U32 index) = 0;
    virtual void SetNormal(const GEVector &normal, U32 index) = 0;
    virtual void SetOpacity(float opacity, U32 index) = 0;
    virtual void SetPoint(const GE3DPoint &point, U32 index) = 0;
    virtual void SetTextureCoordinate(const GETextureCoordinate &coordinate, U32 index) = 0;
    virtual void SetVertex(const GEColor &color, const GE3DPoint &point, const GEVector &normal,
                           const GETextureCoordinate &coordinate, float opacity, U32 index) = 0;
    virtual U32 SizeOf() const = 0;                 // in bytes, with the vertices
};

ASSERT_SIZE(GEVertexArray, 4);

#endif
