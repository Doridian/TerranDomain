#include "GETextureSet.h"

GETextureSet::GETextureSet(U32 texturesInWidth, U32 texturesInHeight, U32 textureTileCoverage)
{
    mNumTexturesInWidth = texturesInWidth;
    mNumTexturesInHeight = texturesInHeight;
    mTextureTileCoverage = textureTileCoverage;
    mTextures.resize(texturesInWidth);
    for (U32 i = 0; i < texturesInWidth; i++)
        mTextures[i].resize(texturesInHeight);
}

GETextureSet::~GETextureSet()
{
    for (U32 i = 0; i < mNumTexturesInWidth; i++) {
        for (U32 j = 0; j < mNumTexturesInHeight; j++) {
            if (mTextures[i][j] != 0)
                mTextures[i][j]->Dereference();
        }
    }
}

void GETextureSet::SetTexture(U32 column, U32 row, GETexture *texture)
{
    if (mTextures[column][row] != 0)
        mTextures[column][row]->Dereference();
    mTextures[column][row] = texture;
    if (mTextures[column][row] != 0)
        mTextures[column][row]->Reference();
}
