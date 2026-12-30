// What the tests of the map generator make maps from: made-up settings, the game's scripts and ours
// (keywords.txt), all from a seed. For compare.cpp, print.cpp and the port's port/programs/maps.cpp.
#ifndef TESTS_RMAP_MAPS_H
#define TESTS_RMAP_MAPS_H

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "../../src/common/RandomMap.h"

#ifdef PORT
enum Placement { kPlacement };          // library_bodies.h's, which VC6's programs begin with
inline void *operator new(size_t, void *memory, Placement) { return memory; }
#endif

typedef S32 (*Step)(RandomMap &map);
typedef S32 (*ReadScript)(RandomMap &map, const UString &name);

static const char *const kSteps[] = {
    "EERMPIMGeneratePlayerPositions",
    "EERMPIMGenerateNeutralPositions",
    "EERMPIMCreatePlayerLandWaterMap",
    "EERMPIMCreateNeutralLandWaterMap",
    "EERMPIMCreateFlatMap",
    "EERMPIMCreateHeightMap",
    "EERMPIMGenerateShallows",
    "EERMPIMFilterHeightMap",
    "EERMPIMGenerateResources",
    "EERMPIMCreateTrees",
};

static RandomMap &MakeEmptyMap(U32 seed)
{
    void *memory = calloc(1, sizeof(RandomMap));
    RandomMap &map = *new (memory, kPlacement) RandomMap;

    map.random.SetSeed(seed);
    memcpy((void *)&map.randomIntegers, (void *)&map.random, sizeof map.random);
    map.seed = seed;
    return map;
}

// The grids, for map.size and map.width, and the teams.
static void AddGrids(RandomMap &map, U32 players)
{
    U32 grid = map.size;
    U32 width = map.width;
    U32 seed = map.seed;
    U32 i;

    map.flat.resize(grid + 1);
    map.occupied.resize(grid + 1);
    map.valid.resize(grid + 1);
    map.heights.resize(grid + 1);
    map.land.resize(grid + 1);
    for (i = 0; i <= grid; i++) {
        map.flat[i].resize(grid + 1, false);
        map.occupied[i].resize(grid + 1, false);
        map.valid[i].resize(grid + 1, false);
        map.heights[i].resize(grid + 1, 0.1f);
        map.land[i].resize(grid + 1, 0);
        for (U32 j = 0; j <= grid; j++)
            if (abs((int)i - (int)width / 2) + abs((int)j - (int)width / 2) < (int)width / 2) {
                map.valid[i][j] = true;
                map.validTiles++;
            }
    }

    // teams of one to three
    for (i = 0; i < players;) {
        RandomMapTeam team;
        U32 size = 1 + (seed / 3 + i) % 3;
        for (U32 j = 0; j < size && i < players; j++)
            team.players.push_back(++i);
        team.positions.resize(team.players.size());
        map.teams.push_back(team);
    }
}

// An input: how much varies with the seed, so that all kinds of map come up.
static RandomMap *MakeMap(U32 seed)
{
    RandomMap &map = MakeEmptyMap(seed);
    U32 grid = seed % 3 == 0 ? 128 : 64;
    U32 width = grid - 6;
    U32 players = 2 + seed % 5;
    U32 inner = seed % 4 == 1 ? 2 : 0;
    U32 outer = seed % 4 == 2 ? 1 : 0;
    U32 i;

    map.size = grid;
    map.width = width;
    map.height = width;
    AddGrids(map, players);
    map.playerRing.center = GE2DPoint(width * 0.5f, width * 0.5f);
    map.playerRing.inner = width * 0.2f;
    map.playerRing.outer = width * 0.3f;
    map.neutralRing.center = map.playerRing.center;
    map.neutralRing.inner = 0.0f;
    map.neutralRing.outer = width * 0.1f;
    map.convergentSampleSize = 10.0f;
    map.convergentThreshold = 0.1f;
    map.maxAngleBetweenTeamMembers = 0.5f;
    map.outerPushFromMapCenter = 3;
    map.innerPushFromMapCenter = 1;
    map.minimumStartPositionToMapEdge = 1;
    map.playerCount = players;
    map.numInnerNeutrals = inner;
    map.numOuterNeutrals = outer;
    map.start = GERectangle(-2.0f, 2.0f, 2.0f, -2.0f);

    map.riverWidth = seed % 2 ? 4 : 0;
    map.teamGrowth = seed % 3 == 1;
    map.percentLand = 0.4f + (seed % 5) * 0.05f;
    map.innerNeutralPercentLand = inner ? 0.1f : 0.0f;
    map.outerNeutralPercentLand = outer ? 0.1f : 0.0f;
    map.innerNeutralPercentFlat = map.outerNeutralPercentFlat = map.playerPercentFlat = 0.25f;
    map.innerNeutralTreePercentage = map.outerNeutralTreePercentage = map.playerTreePercentage = 0.1f;
    map.playerLandChaos = map.innerNeutralLandChaos = map.outerNeutralLandChaos = 0.7f;
    map.playerFlatChaos = map.innerNeutralFlatChaos = map.outerNeutralFlatChaos = 0.9f;
    map.playerLandClumps = map.innerNeutralLandClumps = map.outerNeutralLandClumps = 3;
    map.playerFlatClumps = map.innerNeutralFlatClumps = map.outerNeutralFlatClumps = 2;
    map.maxIterationsClumpGrowth = 1000;
    map.maxLoopCount = 2000;
    map.maxTreeLoopCount = 1000;
    map.waterBorder = seed % 5 == 0 ? 0 : 4;

    map.maxIntElevation = 20;
    map.minIntElevation = -10;
    map.elevationUnit = 1.0f / 30.0f;
    map.landElevationThreshold = 11.0f / 30.0f;
    map.flatElevation = 12.0f / 30.0f;
    map.initialElevation = 0.5f;
    map.elevationScale = 1.0f;
    map.heightMapChaos = 0.7f;
    map.heightMapSmoothness = 0.6f;
    map.coastalToDeeperWaterPercentage = seed % 2 ? 0.5f : 0.0f;
    map.maxResourceElevation = map.maxTreeElevation = 0.9f;

    map.forestChaosLevel = 0.7f;
    map.forestFreeRadius = 5.0f;
    map.forestsPerPlayer = 3;
    map.maxClumpsPerForest = 2;
    map.resourceToEdgeDistance = 2;
    map.resourceToWaterDistance = 2;
    for (i = 0; i < 4; i++)
        map.availableForests.push_back(i);

    map.generateShallows = seed % 3 != 0;
    map.maxShallowConnectionsPerPlayer = seed % 4;
    map.shallowsWidth = 5;
    map.shallowsElevation = 10.6f / 30.0f;

    map.resourceSeperation = 4.0f;
    for (i = 0; i < kResourceTypes; i++) {
        map.resourcePlacementLimit[i].minimum = 9 + i * 4;
        map.resourcePlacementLimit[i].maximum = 60 + i * 20;
        map.resourcePerPlayer[i] = 1 + (seed + i) % 3;
        map.resourcePerNeutralLand[i] = (seed + i) % 4;
    }
    for (i = 0; i < 2; i++) {
        RandomMapHerd herd;
        herd.minimumDistance = 6;
        herd.maximumDistance = 14;
        herd.id = 20 + i;
        herd.animal = 30 + i;
        herd.count = 3 + i * 4;
        map.herds.push_back(herd);
        map.randomHerdSet.push_back(herd.id);
    }
    for (i = 0; i < 4; i++) {
        RandomMapHerdPlacement placement;
        placement.herd = 20 + i % 2;
        placement.isPerPlayer = (i & 1) != 0;
        placement.isRandom = (i & 2) != 0;
        map.herdPlacements.push_back(placement);
    }
    for (i = 0; i < 2; i++) {
        RandomMapRingResource ring;
        ring.type = i == 0 ? kResourceStone : kResourceFish;
        ring.minimum = 5;
        ring.maximum = 12;
        map.ringResources.push_back(ring);
    }
    return &map;
}

// A map from one of the game's scripts, before it's read. names.txt has what
// the scripts use of the game's names, a U (unit) or T (texture) before each.
static RandomMap *MakeScriptMap(U32 seed, const char *directory)
{
    RandomMap &map = MakeEmptyMap(seed);
    FILE *file = fopen("names.txt", "r");
    char line[256];

    while (file != 0 && fgets(line, sizeof line, file) != 0) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == 'U') {
            RandomMapUnitName unit;
            unit.name = line + 2;
            unit.id = map.units.size() + 100;
            unit.size = 1 + map.units.size() % 3;
            map.units.push_back(unit);
        } else {
            RandomMapTextureName texture;
            texture.name = line + 2;
            texture.id = map.textureNames.size() + 1;
            map.textureNames.push_back(texture);
        }
    }
    if (file != 0)
        fclose(file);
    map.scripts = FSFileSpec(UString(directory));
    map.mapSize = seed % 6;
    map.startEpoch = seed % 14;
    map.playerCount = 2 + seed % 5;
    map.size = seed % 3 == 0 ? 128 : 64;
    map.width = map.height = map.size - 6;
    return &map;
}

// What the game does when the script has been read.
static void FinishScriptMap(RandomMap &map)
{
    float half = map.width * 0.5f;

    AddGrids(map, map.playerCount);
    map.playerRing.center = map.neutralRing.center = GE2DPoint(half, half);
    map.playerRing.inner = map.playerInnerRadius * half;
    map.playerRing.outer = map.playerOuterRadius * half;
    map.neutralRing.inner = map.neutralInnerRadius * half;
    map.neutralRing.outer = map.neutralOuterRadius * half;
}

// The game does this between the steps (ee:0066b369).
static void ListWater(RandomMap &map)
{
    map.water.clear();
    for (U32 x = 0; x < map.size; x++)
        for (U32 y = 0; y < map.size; y++)
            if (map.valid[x][y] && map.land[x][y] == 0)
                map.water.push_back(GE2DPoint((float)x, (float)y));
}

static std::vector<UString> GetScripts()
{
    std::vector<UString> scripts;
    WIN32_FIND_DATA found;
    HANDLE search = FindFirstFile("scripts\\*.rmv", &found);

    if (search != INVALID_HANDLE_VALUE) {
        do {
            UString name(found.cFileName);
            scripts.push_back(name.GetSubstring(0, name.GetLength() - 4));
        } while (FindNextFile(search, &found));
        FindClose(search);
    }
    // each system has its own order
    for (U32 i = 1; i < scripts.size(); i++)
        for (U32 j = i; j > 0 && scripts[j] < scripts[j - 1]; j--) {
            UString other = scripts[j];
            scripts[j] = scripts[j - 1];
            scripts[j - 1] = other;
        }
    return scripts;
}

static bool HasLand(const RandomMap &map)
{
    for (U32 i = 0; i < map.areas.size(); i++)
        if (map.areas[i].tiles.size() != 0)
            return true;
    return false;
}

#endif
