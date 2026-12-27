// Questions about the tiles of the random map's grids, and marks on them, as the game asks them. The
// plug-in has the same ones, and more (src/rmap/Tiles.h). The names are ours.
#ifndef COMMON_RANDOMMAPTILES_H
#define COMMON_RANDOMMAPTILES_H

#include "../lle/UMath.h"
#include "RandomMap.h"

inline bool RandomMapIsOnMap(const BoolGrid &valid, U32 x, U32 y)
{
    return x < valid.size() && y < valid.size() && valid[x][y];
}

inline bool RandomMapIsWater(const OwnerGrid &land, U32 x, U32 y)
{
    return land[x][y] == 0;
}

// which of a terrain's textures an elevation has: they are for -10 to 20
inline U32 RandomMapGetTexture(float elevation)
{
    U32 index = UMFloorUnsigned(UMFloor(elevation) - -10.0f);
    if (index > 30)
        index = 30;
    return index;
}

// whether nothing is within distance of the tile, in the map
inline bool RandomMapIsFree(const BoolGrid &valid, const BoolGrid &occupied, U32 x, U32 y, U32 distance)
{
    U32 size = valid.size();
    U32 fromX = x - distance;
    U32 toX = x + distance;
    U32 fromY = y - distance;
    U32 toY = y + distance;
    bool isFree = true;

    if (fromX >= size)
        fromX = 0;
    if (fromY >= size)
        fromY = 0;
    if (toX >= size)
        toX = size - 1;
    if (toY >= size)
        toY = size - 1;
    for (U32 i = fromX; i <= toX && isFree; i++)
        for (U32 j = fromY; j <= toY && isFree; j++)
            isFree = valid[i][j] && !occupied[i][j];
    return isFree;
}

// whether the square around the tile reaches over the map's edge
inline bool RandomMapIsNearEdge(const BoolGrid &valid, U32 x, U32 y, U32 distance)
{
    U32 size = valid.size();
    U32 fromX = x - distance;
    U32 toX = x + distance + 1;
    U32 fromY = y - distance;
    U32 toY = y + distance + 1;

    return !(fromX < size && toX < size && fromY < size && toY < size
             && valid[fromX][fromY] && valid[fromX][toY] && valid[toX][fromY] && valid[toX][toY]);
}

inline void RandomMapOccupy(BoolGrid &grid, U32 x, U32 y, U32 size)
{
    U32 gridSize = grid.size();

    for (U32 i = 0; i < size; i++)
        for (U32 j = 0; j < size; j++)
            if (x + i < gridSize && y + j < gridSize)
                grid[x + i][y + j] = true;
}

#endif
