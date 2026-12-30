// The original sorts textures by where they are in memory, and draws the ground's layers, units and effects in that
// order: with its heap, that of loading. The port goes by a number that they get when they're made.
#ifndef LLE_GETEXTUREORDER_H
#define LLE_GETEXTUREORDER_H

class GETexture;

#ifdef PORT
bool GEIsTextureBefore(const GETexture *first, const GETexture *second);        // NULL is before all

struct GETextureOrder {
    bool operator()(const GETexture *first, const GETexture *second) const { return GEIsTextureBefore(first, second); }
};

#define BY_TEXTURE , GETextureOrder             // after the types of a map from textures
#else
#define GEIsTextureBefore(first, second) ((first) < (second))
#define BY_TEXTURE
#endif

#endif
