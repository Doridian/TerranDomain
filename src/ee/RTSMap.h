// RTSMap: the engine's part of the map. It isn't decompiled yet: this is only
// what units need of it.
#ifndef EE_RTSMAP_H
#define EE_RTSMAP_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class RTSTile;

class RTSMap {
public:
    RTSTile *GetTile(U32 x, U32 y)
    {
        return x < mSize && y < mSize ? mTiles[y * mSize + x] : NULL;
    }

    unsigned char mUnknown[0x1816d4];
    RTSTile **mTiles;                   // a row after the other
    unsigned char mUnknown1816d8[0x24];
    U32 mSize;                          // in tiles, both ways
};

#endif
