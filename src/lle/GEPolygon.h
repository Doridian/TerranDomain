// GEPolygon: a triangle with its own colours, as the first models had them
// (lle's exports).
#ifndef LLE_GEPOLYGON_H
#define LLE_GEPOLYGON_H

#include "GEColor.h"
#include "GETextureCoordinate.h"

class GEMaterial;

class LLE_API GEPolygon {
public:
    // each corner is 0, 1 or 2
    const GEColor &GetBaseColor(U32 corner) const { return mBaseColors[corner]; }
    void GetTextureCoordinate(GETextureCoordinate &coordinate, U32 corner) { coordinate = mTextureCoordinates[corner]; }
    GEMaterial *GetMaterial() const { return mMaterial; }
    float GetOpacity(U32 corner) const { return mOpacities[corner]; }
    float GetFogIntensity(U32 corner) const { return mFogIntensities[corner]; }
    U32 GetVertex(U32 corner) const { return mVertices[corner]; }
    U32 GetIndex() const { return mIndex; }
    bool GetIsUsed() const { return mIsUsed; }

    void SetBaseColor(const GEColor &color)
    {
        mBaseColors[0] = color;
        mBaseColors[1] = color;
        mBaseColors[2] = color;
    }
    void SetBaseColor(const GEColor &color, U32 corner) { mBaseColors[corner] = color; }
    void SetTextureCoordinate(GETextureCoordinate &coordinate, U32 corner) { mTextureCoordinates[corner] = coordinate; }
    void SetOpacity(float opacity) { mOpacities[2] = mOpacities[1] = mOpacities[0] = opacity; }
    void SetOpacity(float opacity, U32 corner) { mOpacities[corner] = opacity; }
    void SetFogIntensity(float intensity)
    {
        mFogIntensities[2] = mFogIntensities[1] = mFogIntensities[0] = intensity;
    }
    void SetFogIntensity(float intensity, U32 corner) { mFogIntensities[corner] = intensity; }
    void SetVertex(U32 vertex, U32 corner) { mVertices[corner] = vertex; }
    void SetIsUsed(bool isUsed) { mIsUsed = isUsed; }

private:
    GEPolygon(U32 index)
    {
        mMaterial = 0;
        mIndex = index;
        mOpacities[0] = 1.0f;
        mOpacities[1] = 1.0f;
        mOpacities[2] = 1.0f;
        mFogIntensities[0] = 1.0f;
        mFogIntensities[1] = 1.0f;
        mFogIntensities[2] = 1.0f;
    }

    GEColor mBaseColors[3];
    GETextureCoordinate mTextureCoordinates[3];
    GEMaterial *mMaterial;
    float mOpacities[3];
    float mFogIntensities[3];
    U32 mVertices[3];
    U32 mIndex;
    bool mIsUsed;
};

ASSERT_SIZE(GEPolygon, 0x6c);

#endif
