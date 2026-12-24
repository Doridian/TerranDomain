// GETextureSet: the textures of one kind of ground, or the images of the
// water, in columns and rows (lle's exports).
#ifndef LLE_GETEXTURESET_H
#define LLE_GETEXTURESET_H

#include <vector>

#include "GETexture.h"
#include "GETextureCoordinate.h"

class LLE_API GETextureSet {
public:
    GETextureSet(U32 texturesInWidth, U32 texturesInHeight, U32 textureTileCoverage);
    ~GETextureSet();

    // the one that's on a tile
    GETexture *GetTexture(U32 x, U32 y)
    {
        return mTextures[x / mTextureTileCoverage % mNumTexturesInWidth][y / mTextureTileCoverage % mNumTexturesInHeight];
    }
    void GetTextureCoordinate(U32 x, U32 y, GETextureCoordinate &coordinate)
    {
        coordinate.SetU((float)(x % mTextureTileCoverage) / (float)mTextureTileCoverage);
        coordinate.SetV((float)(y % mTextureTileCoverage) / (float)mTextureTileCoverage);
    }
    // the original's bug: only the column, and the row is an argument of its own
    void GetTextureIndices(U32 x, U32, U32 &column, U32) { column = x / mTextureTileCoverage % mNumTexturesInWidth; }
    U32 GetNumTexturesInHeight() { return mNumTexturesInHeight; }
    U32 GetNumTexturesInWidth() { return mNumTexturesInWidth; }
    U32 GetTextureTileCoverage() { return mTextureTileCoverage; }
    void SetTexture(U32 column, U32 row, GETexture *texture);   // takes a reference of its own
    void SetTextureTileCoverage(U32 tiles) { mTextureTileCoverage = tiles; }

private:
    std::vector<std::vector<GETexture *> > mTextures;           // [column][row], or 0
    U32 mNumTexturesInWidth;
    U32 mNumTexturesInHeight;
    U32 mTextureTileCoverage;                                   // tiles along a texture's side
};

ASSERT_SIZE(GETextureSet, 0x1c);

#endif
