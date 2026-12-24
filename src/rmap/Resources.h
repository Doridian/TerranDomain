// Where the map's resources go: what a tile has to be like for one.
#ifndef RMAP_RESOURCES_H
#define RMAP_RESOURCES_H

#include "../common/RandomMap.h"
#include "Points.h"

// do the heights of the tile's corners differ by more than a unit
bool FUN_10013fbd(const RandomMap &map, U32 x, U32 y);
// how many such tiles are within distance
U32 FUN_10014307(const RandomMap &map, U32 x, U32 y, U32 distance);
bool FUN_100140e6(const RandomMap &map, S32 type, U32 x, U32 y);    // may one be there
bool FUN_100151f9(const RandomMap &map, U32 x, U32 y);              // may a fish be there

// What has been placed on each area: its position first, then the resources and
// herds. New ones keep the distance to these.
typedef std::vector<PointList> PlacedPoints;

S32 FUN_10002bc6(RandomMap &map);                       // GenerateResources
void FUN_1001439b();            // forgets the order below: when a script is read

void FUN_10014aad(RandomMap &map, PlacedPoints &placed, S32 type);  // that type everywhere
void FUN_10014b19(RandomMap &map, PlacedPoints &placed, S32 type, U32 area);    // for a player
void FUN_10015299(RandomMap &map, PlacedPoints &placed, S32 type);  // for the neutrals
void FUN_1001533d(RandomMap &map, PlacedPoints &placed, S32 type, U32 area);    // one on a neutral
void FUN_1001568e(RandomMap &map, PlacedPoints &placed);            // ringResources, for the players

void FUN_100143ad(RandomMap &map, PlacedPoints &placed);            // the herds
void FUN_10014634(RandomMap &map, PlacedPoints &placed, const RandomMapHerd &herd);     // on a neutral
void FUN_10014934(RandomMap &map, PlacedPoints &placed, const RandomMapHerd &herd, U32 area);   // near a player
bool FUN_100147a7(const RandomMap &map, const RandomMapHerd &herd, U32 distance, U32 x, U32 y);
void FUN_10013c13(RandomMap &map, PlacedPoints &placed, const RandomMapHerd &herd, U32 x, U32 y, U32 distance,
                  U32 area);
void FUN_10013db2(RandomMap &map, PlacedPoints &placed, const RandomMapHerd &herd, const GE2DPoint &point, U32 area);

void FUN_10014e1a(RandomMap &map, PlacedPoints &placed, S32 type, const GE2DPoint &point, U32 area);
void FUN_10014e36(RandomMap &map, PlacedPoints &placed, S32 type, const GE2DPoint &point, U32 area);
// far enough from all that was placed, and at the type's distance from the player
bool FUN_1001506d(const RandomMap &map, const PlacedPoints &placed, S32 type, U32 x, U32 y, U32 area);
// the one of the points that's farther from the area's position
const GE2DPoint &FUN_100155cc(const RandomMap &map, U32 area, const GE2DPoint &first, const GE2DPoint &second);
U32 FUN_10015666(const RandomMap &map, S32 type, U32 area);
// The order in which the neutrals get resources: an inner and an outer one in
// turn, the next one far from the last.
void FUN_10015a2c(RandomMap &map);

#endif
