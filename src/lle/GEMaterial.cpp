#include "GEMaterial.h"

#include "GETexture.h"

GEMaterial::GEMaterial(U32 textureCount, U32 lodCount)
{
    mTextureCount = textureCount;
    mTextures = new GETexture *[textureCount];
    mPolygonStartingIndices = new U32[lodCount];
    mPolygonRangeLengths = new U32[lodCount];
    for (U32 i = 0; i < mTextureCount; i++)
        mTextures[i] = 0;
    mTextureIndex = 0;
    mLODCount = lodCount;
    mOpacity = 1.0f;
}

GEMaterial::~GEMaterial()
{
    for (U32 i = 0; i < mTextureCount; i++) {
        if (mTextures[i] != 0)
            mTextures[i]->Dereference();
    }
    delete[] mTextures;
    delete[] mPolygonStartingIndices;
    delete[] mPolygonRangeLengths;
}

void GEMaterial::SetTexture(GETexture *texture, U32 screen)
{
    if (mTextures[screen] != 0)
        mTextures[screen]->Dereference();
    mTextures[screen] = texture;
    if (texture != 0)
        texture->Reference();
}

U32 GEMaterial::SizeOf()
{
    return sizeof(GEMaterial) - sizeof(UReferenceCounter) - sizeof(UString) + mName.SizeOf()
        + mTextureCount * sizeof(*mTextures) + mLODCount * sizeof(*mPolygonStartingIndices)
        + mLODCount * sizeof(*mPolygonRangeLengths);
}
