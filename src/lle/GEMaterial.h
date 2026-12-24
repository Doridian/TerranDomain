// GEMaterial: how a part of a model looks, and which triangles and vertices it
// is (lle's exports).
#ifndef LLE_GEMATERIAL_H
#define LLE_GEMATERIAL_H

#include "GEColor.h"
#include "UReferenceCounter.h"
#include "UString.h"

class GEModel;
class GETexture;

class LLE_API GEMaterial : public UReferenceCounter {
    friend class GEModel;           // makes them

public:
    GEColor &GetColor() { return mColor; }
    U32 GetLODCount() { return mLODCount; }
    UString &GetName() { return mName; }
    float GetOpacity() { return mOpacity; }
    // in each level of detail, its first triangle and how many
    U32 GetPolygonStartingIndex(U32 lod) { return mPolygonStartingIndices[lod]; }
    U32 GetPolygonRangeLength(U32 lod) { return mPolygonRangeLengths[lod]; }
    GETexture *GetTexture(U32 screen) const { return mTextures[screen]; }
    U32 GetTextureIndex() { return mTextureIndex; }         // which image of the texture
    U32 GetVertexStartingIndex() { return mVertexStartingIndex; }
    U32 GetVertexRangeLength() { return mVertexRangeLength; }

    void SetColor(const GEColor &color) { mColor = color; }
    void SetName(const UString &name) { mName = name; }
    void SetOpacity(float opacity) { mOpacity = opacity; }
    void SetPolygonStartingIndex(U32 index, U32 lod) { mPolygonStartingIndices[lod] = index; }
    void SetPolygonRangeLength(U32 length, U32 lod) { mPolygonRangeLengths[lod] = length; }
    void SetTexture(GETexture *texture, U32 screen);        // takes a reference of its own
    void SetTextureIndex(U32 index) { mTextureIndex = index; }
    void SetVertexStartingIndex(U32 index) { mVertexStartingIndex = index; }
    void SetVertexRangeLength(U32 length) { mVertexRangeLength = length; }

    U32 SizeOf();

protected:
    virtual ~GEMaterial();

private:
    GEMaterial(U32 textureCount = 1, U32 lodCount = 1);

    UString mName;
    GEColor mColor;
    GETexture **mTextures;                                  // one for each screen
    U32 mTextureCount;
    U32 *mPolygonStartingIndices;
    U32 *mPolygonRangeLengths;
    U32 mVertexStartingIndex;
    U32 mVertexRangeLength;
    U32 mTextureIndex;
    U32 mLODCount;
    float mOpacity;
};

ASSERT_SIZE(GEMaterial, 0x48);

#endif
