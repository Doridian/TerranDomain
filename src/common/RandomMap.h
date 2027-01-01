// The random map: what the game (EERandomMap, ee:0066b434) and a map generator
// (the plug-in Default.dll, module rmap) share. The game fills in the seed, the
// sizes, the players and the names, the plug-in reads the map's script and
// makes the map in it, one EERMPIM* call at a time. docs/RANDOMMAP.md.
//
// The fields that a script sets have its keywords' names (rmap:1000c6d0); the
// others' names, and those of the structs, are ours.
#ifndef COMMON_RANDOMMAP_H
#define COMMON_RANDOMMAP_H

#include "StaticAssert.h"
#include "Types.h"
#include "../common/Spend.h"
#include "../lle/FSFileSpec.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GERectangle.h"
#include "../lle/URandom.h"
#include "../lle/UString.h"

#include <vector>

// by x, then y; one more than the map's tiles both ways
typedef std::vector<std::vector<bool> > BoolGrid;
typedef std::vector<std::vector<float> > FloatGrid;
typedef std::vector<std::vector<S32> > OwnerGrid;

// OwnerGrid's: 0 is water; a player's land has the player's number, from 1 on;
// neutral land kNeutralOwner and its index
enum { kNeutralOwner = 0x400 };
#ifdef PORT
enum { kMoonOwner = 0x8000 };   // The Art of Conquest's: with a neutral owner, a moon's

// of a map's characteristics (The Art of Conquest's), by the scripts' names
enum {
    kPlanetsMap = 4,            // every land is a planet with a climate of its own
    kEarthMap = 8,              // one planet in the map's middle
    kMarsMap = 16               // and another
};
#endif

// a land area's team when it is no player's
enum {
    kOuterNeutralTeam = -15,
    kInnerNeutralTeam = -16,
#ifdef PORT
    kMoonTeam = -14,
#endif
};

// the resources, in the order of the arrays below
enum ResourceType {
    kResourceStone = 0,
    kResourceGold = 1,
    kResourceTree = 2,
    kResourceBerry = 3,
    kResourceAnimal = 4,
    kResourceFish = 5,
    kResourceSteel = 6,         // or iron
    kResourceTypes = 7
};

struct RandomMapDistances {     // squared, in tiles
    U32 minimum;
    U32 maximum;
};

struct RandomMapLandArea {      // a player's or a neutral's
    std::vector<GE2DPoint> tiles;
    std::vector<GE2DPoint> clumps;      // where each clump of it started
    GE2DPoint position;
    float radius;               // to its farthest tile, players only
    S32 number;                 // a player's from 1 on, a neutral's from 0
    S32 team;
    U32 tileCount;
    bool isNeutral;
    bool isOuter;
    bool isPlaced;
#ifdef PORT
    bool isMoon = false;        // a neutral one that is round and small, The Art of Conquest's
    U32 planet = 0;             // of ours (port/Planets.h)
#endif
};

struct RandomMapUnitName {      // for the names in a script
    UString name;
    S32 id;
    S32 size;                   // in tiles, at least 1
};

// (two structs, though they're alike: the game has a push_back for each)
struct RandomMapTerrainName {
    UString name;
    S32 id;
};

struct RandomMapTextureName {
    UString name;
    S32 id;
};

struct RandomMapTeam {
    RandomMapTeam() {}
    RandomMapTeam(const RandomMapTeam &other)
    {
        for (U32 i = 0; i < other.players.size(); i++) {
            players.push_back(other.players[i]);
            positions.push_back(other.positions[i]);
        }
    }

    void Clear() { players.clear(); positions.clear(); }    // (these two are our names)
    void Add(S32 player)
    {
        SPEND(1, players.size());
        players.push_back(player);
        positions.push_back(GE2DPoint(0.0f, 0.0f));
    }
    U32 GetSize() const { return players.size(); }

    std::vector<S32> players;           // from 1 on
    std::vector<GE2DPoint> positions;
};

struct RandomMapResource {      // one that was placed
    GE2DPoint position;
    S32 type;
    S32 kind;                   // of tree: the forest's index
};

struct RandomMapUnit {          // one to place for every player
    float angle;
    float x;                    // from the player's position; in a ring, the
    float y;                    // least and the greatest distance
    S32 unit;
    S32 field_10;
    bool isWorlds;              // nobody's
    bool isInRing;
    bool isAbsolute;
};

struct RandomMapWall {          // from the player's position
    S32 fromX;
    S32 fromY;
    S32 toX;
    S32 toY;
    S32 unit;
};

struct RandomMapTerrain {
    S32 id;
    S32 textures[31];           // for the elevations -10 to 20
};

struct RandomMapTerrainRegion { // of the terrain fractal's values
    float low;
    float high;
    S32 terrain;
};

struct RandomMapClump {
    RandomMapClump() { radius = 0.0f; }

    void FUN_100092e6(const GE2DPoint &point);          // widens the radius to it

    GE2DPoint center;
    float radius;
};

struct RandomMapForest {
    std::vector<S32> trees;
    S32 id;
    S32 texture;
};

struct RandomMapHerd {
    U32 minimumDistance;
    U32 maximumDistance;
    S32 id;
    S32 animal;
    U32 count;
};

struct RandomMapHerdPlacement {
    S32 herd;
    bool isPerPlayer;
    bool isRandom;
};

struct RandomMapRingResource {
    S32 type;
    S32 minimum;
    S32 maximum;
};

struct RandomMapRing {
    GE2DPoint center;
    float inner;
    float outer;
};

#ifdef PORT
struct RandomMapPlanet {        // a disc with land and seas
    GE2DPoint center;
    float radius;
};
#endif

struct RandomMap {
    URandom random;
    URandomIntegers randomIntegers;
    FSFileSpec scripts;                                 // 20 their directory
    RandomMapDistances resourcePlacementLimit[kResourceTypes];  // 68
    BoolGrid flat;                                      // a0
    FloatGrid heights;                                  // b0 0 to 1
    OwnerGrid land;                                     // c0
    BoolGrid occupied;                                  // d0
    std::vector<RandomMapLandArea> areas;               // e0 the players', outer neutrals, inner ones
    BoolGrid valid;                                     // f0 the map is a diamond in the grid
    std::vector<RandomMapUnitName> units;               // 100
    std::vector<RandomMapTeam> teams;                   // 110
    std::vector<RandomMapResource> resources;           // 120
    std::vector<GE2DPoint> water;                       // 130 its tiles, where fish may be: the game's
    std::vector<RandomMapTerrainName> terrainNames;     // 140
    std::vector<RandomMapTextureName> textureNames;     // 150
    std::vector<RandomMapUnit> startUnits;              // 160
    std::vector<RandomMapWall> walls;                   // 170
    std::vector<RandomMapTerrain> terrains;             // 180
    std::vector<RandomMapTerrainRegion> terrainRegions; // 190
    std::vector<std::vector<RandomMapClump> > flatClumps;   // 1a0 of each area
    std::vector<S32> availableAnimals;                  // 1b0
    std::vector<RandomMapForest> forests;               // 1c0
    std::vector<S32> availableForests;                  // 1d0 indices of forests
    std::vector<RandomMapHerd> herds;                   // 1e0
    std::vector<S32> randomHerdSet;                     // 1f0 ids of herds
    std::vector<RandomMapHerdPlacement> herdPlacements; // 200
    std::vector<RandomMapRingResource> ringResources;   // 210
    GERectangle start;                                  // 220 of the start units and walls
    RandomMapRing playerRing;                           // 230 and the outer neutrals'
    RandomMapRing neutralRing;                          // 240 the inner neutrals'
    S32 mapSize;                                        // 250 0 (tiny) to 5 (gigantic)
    S32 startEpoch;
    S32 playerCount;

    float coastalToDeeperWaterPercentage;               // 25c
    float convergentSampleSize;
    float convergentThreshold;
    float elevationScale;
    float elevationUnit;                                // 26c 1 / (maxIntElevation - minIntElevation)
    float flatElevation;
    float forestChaosLevel;
    float forestFreeRadius;
    float initialElevation;
    float innerNeutralFlatChaos;                        // 280
    float innerNeutralLandChaos;
    float innerNeutralPercentFlat;
    float innerNeutralPercentLand;
    float innerNeutralTreePercentage;
    float landElevationThreshold;
    float maxAngleBetweenTeamMembers;                   // 298 radians, degrees in a script
    float maxResourceElevation;
    float maxTreeElevation;
    float neutralInnerRadius;
    float neutralOuterRadius;
    float outerNeutralFlatChaos;
    float outerNeutralLandChaos;                        // 2b0
    float outerNeutralPercentFlat;
    float outerNeutralPercentLand;
    float outerNeutralTreePercentage;
    float percentLand;
    float playerFlatChaos;
    float playerInnerRadius;
    float playerLandChaos;
    float playerOuterRadius;                            // 2d0
    float playerPercentFlat;
    float playerTreePercentage;
    float terrainChaos;
    float shallowsElevation;
    float heightMapChaos;
    float heightMapSmoothness;
    float landfillPercentage;
    float resourceSeperation;                           // 2f0

    S32 maxIntElevation;
    S32 maxIterationsClumpGrowth;
    U32 maximumTreesPerClump;
    S32 minIntElevation;                                // 300
    S32 waterBorder;
    S32 shallowsWidth;
    U32 maxShallowConnectionsPerPlayer;
    S32 outerPushFromMapCenter;
    S32 innerPushFromMapCenter;
    S32 minimumStartPositionToMapEdge;
    S32 resourceTerrainTexture[kResourceTypes];         // 31c
    U32 resourcePerPlayer[kResourceTypes];              // 338
    U32 resourcePerNeutralLand[kResourceTypes];         // 354
    U32 forestsPerPlayer;                               // 370
    U32 innerNeutralFlatClumps;
    U32 innerNeutralLandClumps;
    U32 width;                                          // 37c the map's, before size is made a power of 2
    U32 size;                                           // 380 of the grids, without the last row
    U32 height;
    U32 maxClumpsPerForest;                             // 388
    U32 maxLoopCount;
    U32 maxTreeLoopCount;
    U32 numInnerNeutrals;
    U32 numOuterNeutrals;
    U32 landPlayers;                                    // 39c the players in teams
    U32 outerNeutralFlatClumps;
    U32 outerNeutralLandClumps;
    U32 playerFlatClumps;
    U32 playerLandClumps;
    U32 seed;                                           // 3b0
    S32 riverWidth;
    U32 validTiles;
    U32 resourceToEdgeDistance;
    U32 resourceToWaterDistance;                        // 3c0
    U32 mapCharacteristics;
    S32 cliffTexture;
    bool teamGrowth;
    bool filterHeightMap;
    bool testingLandDistribution;
    bool generateShallows;
#ifdef PORT
    // The Art of Conquest's: what isn't land is space. The fields above keep their places, so these
    // come last. moonRing, mapRadius, climates and firstClimate are the game's (our names)
    bool isSpaceMap = false;
    U32 numMoons = 0;
    U32 moonSize = 5;                                   // about what its side would be
    U32 moonResources = 5;                              // gold and iron on each
    RandomMapRing moonRing;                             // outside the players'
    float mapRadius = 0.0f;
    U32 climates = 0;                                   // of a planets' map: a hundred of the terrain regions' numbers each
    U32 firstClimate = 0;                               // drawn for each map

    // Ours: planets with seas (port/Planets.h)
    U32 numPlanets = 0;
    std::vector<RandomMapPlanet> planets;

    U32 GetClimate(U32 x, U32 y) const
    {
        return climates != 0 ? (firstClimate + (planets.empty() ? land[x][y] : (S32)GetPlanet(x, y))) % climates : 0;
    }
    // the one that it is on, or that is the nearest
    U32 GetPlanet(U32 x, U32 y) const
    {
        U32 nearest = 0;
        float least = 0.0f;
        for (U32 i = 0; i < planets.size(); i++) {
            float distance = GE2DPoint((float)x, (float)y).DistanceTo(planets[i].center) - planets[i].radius;
            if (i == 0 || distance < least) {
                least = distance;
                nearest = i;
            }
        }
        return nearest;
    }
    // once the lands are made: where no land is, unless there are seas
    bool IsSpace(U32 x, U32 y) const
    {
        if (!isSpaceMap || land[x][y] != 0)
            return false;
        if (planets.empty())
            return true;
        const RandomMapPlanet &planet = planets[GetPlanet(x, y)];
        return GE2DPoint((float)x, (float)y).DistanceTo(planet.center) > planet.radius;
    }
    float GetPlanetRadius() const { return (mapRadius - waterBorder) * 0.75f; }     // Earth's or Mars's
    bool IsOnePlanet() const { return isSpaceMap && (mapCharacteristics & (kEarthMap | kMarsMap)) != 0; }
#endif
};

#ifndef PORT
ASSERT_SIZE(RandomMapLandArea, 0x3c);
ASSERT_SIZE(RandomMapUnitName, 0x18);
ASSERT_SIZE(RandomMapUnit, 0x18);
ASSERT_SIZE(RandomMap, 0x3d0);
#endif

#endif
