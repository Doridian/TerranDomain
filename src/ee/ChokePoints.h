// The search for choke points: narrow places of the land between water, large forests
// and the map's edge. The names of the file and what's in it are ours.
// docs/PATHFINDING.md.
#ifndef EE_CHOKEPOINTS_H
#define EE_CHOKEPOINTS_H

#include "../common/Types.h"

class EEMap;
class RTSTile;

// what an obstacle's tile counts in DAT_008cf568
enum { kObstacle = 54 };

void FUN_00420711(EEMap *map, S32 distance);    // finds them all, for EEAIContinentManager
void FUN_00420554(S32 *from, S32 *to, S32 width, S32 height, bool isFirst);     // spreads the obstacles by a tile
void FUN_00420844(EEMap *map, S32 *values);     // DAT_008cf568, made if it isn't there
void FUN_00420946(EEMap *map);                  // makes choke points of the marked tiles
// whether a tile is an obstacle, and the id of the area that makes it one
bool FUN_00420a98(RTSTile *tile, S32 x, S32 y, S32 *owner);

void FUN_005248d4();                            // nothing, for when all is done; the linker folds it with others

// Of each tile, while they are being looked for; else NULL
extern S32 *DAT_008cf568;                       // kObstacle or 0
extern S32 *DAT_008cf56c;                       // the id of the obstacle that is nearest
extern bool *DAT_008cf570;                      // whether different obstacles meet there

#endif
