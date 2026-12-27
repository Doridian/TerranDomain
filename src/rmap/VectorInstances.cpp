// The members of the library's vectors that are functions of their own in the
// original, once for each type (docs/DECOMPILING.md, "The STL"): those of
// plain types.
#ifndef PORT
#define DINKUM_BODIES
#undef DINKUM_INLINE_DEEPER
#undef DINKUM_COPY_CALLED
#define DINKUM_MADE_IN_PLACE
#define DINKUM_INSERT_SPENDS DINKUM_SPEND8, DINKUM_SPEND8, DINKUM_SPEND8, DINKUM_SPEND8, size(), size()     // bool needs more

#include "VectorInstances.h"

INSTANCES(Bools, bool)
INSTANCES(Numbers, U32)
INSTANCES(Longs, S32)
INSTANCES(Floats, float)
INSTANCES(FlatClumps, EEFlatClumps *)
INSTANCES(LandClumps, EELandClumps *)
INSTANCES(Tiles, TilePosition)
INSTANCES(RingPositions, RingPosition)
INSTANCES(Units, RandomMapUnit)
INSTANCES(Terrains, RandomMapTerrain)
INSTANCES(Regions, RandomMapTerrainRegion)
INSTANCES(Herds, RandomMapHerd)
INSTANCES(Placements, RandomMapHerdPlacement)
INSTANCES(RingResources, RandomMapRingResource)
INSTANCES(Walls, RandomMapWall)

// where a function calls these instead of having them inline
S32 &(Longs::*gBackLongs)() = &Longs::back;
RandomMapHerd &(Herds::*gIndexHerds)(size_t) = &Herds::operator[];
typedef std::vector<RandomMapTeam> Teams;
RandomMapTeam &(Teams::*gIndexTeams)(size_t) = &Teams::operator[];
typedef std::vector<UString> Strings;
UString &(Strings::*gIndexStrings)(size_t) = &Strings::operator[];

#endif
