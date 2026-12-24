// What is made for each land area in turn: its land, its flat parts and its
// forests. The percentages of the script say how many tiles each gets.
#ifndef RMAP_AREAS_H
#define RMAP_AREAS_H

#include "LandClumps.h"

// makes the clumps for the area of that index
typedef EELandClumps *(*LandClumpsFactory)(RandomMap &map, std::vector<S32> &radii, U32 area, U32 count, float chaos,
                                           U32 tiles);

S32 FUN_1000115e(RandomMap &map);       // CreateFlatMap
// CreatePlayerLandWaterMap. All areas grow at the same time, a step each.
S32 FUN_1000149a(RandomMap &map, LandClumpsFactory create, bool withPlayers, bool withNeutrals);
S32 FUN_10001b86(RandomMap &map);       // CreateTrees

// islands when there are rivers, else land that may touch
EELandClumps *FUN_10006fd5(RandomMap &map, std::vector<S32> &radii, U32 area, U32 count, float chaos, U32 tiles);

#endif
