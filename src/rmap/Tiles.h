// Questions about the tiles of the random map's grids, and marks on them.
#ifndef RMAP_TILES_H
#define RMAP_TILES_H

#include "../common/RandomMap.h"

// on the map?
bool FUN_10002139(const BoolGrid &valid, U32 x, U32 y);
// within distance of the tile: is there water, is anything occupied (true when
// nothing is), does the square around the tile reach over the map's edge
bool FUN_100134b4(const BoolGrid &valid, const OwnerGrid &land, U32 x, U32 y, U32 distance);
bool FUN_1001356e(const BoolGrid &valid, const BoolGrid &occupied, U32 x, U32 y, U32 distance);
bool FUN_10013628(const BoolGrid &valid, U32 x, U32 y, U32 distance);
// water next to land
bool FUN_100136a3(const OwnerGrid &land, U32 x, U32 y);
// the tile belongs to that player or neutral, both from 0 on
bool FUN_1001372f(const OwnerGrid &land, U32 x, U32 y, S32 owner, bool isNeutral);
void FUN_1001376f(BoolGrid &grid, U32 x, U32 y, U32 size);
void FUN_100137d2(BoolGrid &grid, const GE2DPoint &from, const GE2DPoint &to, float width);

#endif
