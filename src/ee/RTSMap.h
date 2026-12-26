// RTSMap: the engine's part of the map. It isn't decompiled yet: this is only
// what units need of it.
#ifndef EE_RTSMAP_H
#define EE_RTSMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/GETerrainMesh.h"

class RTSTile;

class RTSMap : public FSRestorable {
public:
    virtual ~RTSMap();

    RTSTile *GetTile(U32 x, U32 y)
    {
        return x < mSize && y < mSize ? mTiles[y * mSize + x] : NULL;
    }

    GETerrainMesh &GetTerrainMesh() { return mTerrainMesh; }
    bool IsOnEdge(S32 x, S32 y) const
    {
        return x + y == mUnknown1816ec || y - x == mUnknown1816f4 || x + y == mUnknown1816f0
            || x - y == mUnknown1816f4;
    }
    RTSTile *FUN_0040dd00(const U2DPoint<S32> &tile)            // NULL outside
    {
        return GetTile(tile.GetX(), tile.GetY());
    }
    S32 GetSize() const { return mSize; }               // (our name)
    GETerrainMesh &GetTerrainMesh() { return mTerrainMesh; }

    unsigned char mUnknown4[0x18];
    GETerrainMesh mTerrainMesh;         // 1c
    unsigned char mUnknown1816b0[0x24];
    RTSTile **mTiles;                   // 1816d4 a row after the other
    unsigned char mUnknown1816d8[0x14];
    // the map is a rhombus on its corner: x + y and x - y of its edges
    S32 mUnknown1816ec;                 // x + y, one side
    S32 mUnknown1816f0;                 // and the other
    S32 mUnknown1816f4;                 // the difference, both ways
    unsigned char mUnknown1816f8[4];
    U32 mSize;                          // in tiles, both ways
};

#endif
