// Runs the original Default.dll and src/rmap on the same input, step by step,
// and compares all they leave in the map, the random generators included.
// Built and run by tools/rmap_test.py.
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "../../src/rmap/Areas.h"
#include "../../src/rmap/HeightMap.h"
#include "../../src/rmap/Positions.h"
#include "../../src/rmap/Resources.h"
#include "../../src/rmap/Shallows.h"

typedef S32 (*Step)(RandomMap &map);

static S32 CreateLand(RandomMap &map) { return FUN_1000149a(map, FUN_10006fd5, true, true); }

static S32 PlaceNeutrals(RandomMap &map) { return FUN_10002173(map, (float)map.riverWidth); }

static const struct {
    const char *name;
    Step ours;
} kSteps[] = {
    { "EERMPIMGeneratePlayerPositions", FUN_10002438 },
    { "EERMPIMGenerateNeutralPositions", PlaceNeutrals },
    { "EERMPIMCreatePlayerLandWaterMap", CreateLand },
    { "EERMPIMCreateFlatMap", FUN_1000115e },
    { "EERMPIMCreateHeightMap", FUN_1000a301 },
    { "EERMPIMFilterHeightMap", FUN_1000a38a },
    { "EERMPIMGenerateShallows", FUN_10002c87 },
    { "EERMPIMGenerateResources", FUN_10002bc6 },
    { "EERMPIMCreateTrees", FUN_10001b86 },
};

// An input: how much varies with the seed, so that all kinds of map come up.
static RandomMap *MakeMap(U32 seed)
{
    void *memory = calloc(1, sizeof(RandomMap));
    RandomMap &map = *new (memory, kPlacement) RandomMap;
    U32 grid = seed % 3 == 0 ? 128 : 64;
    U32 width = grid - 6;
    U32 players = 2 + seed % 5;
    U32 inner = seed % 4 == 1 ? 2 : 0;
    U32 outer = seed % 4 == 2 ? 1 : 0;
    U32 i;

    map.random.SetSeed(seed);
    map.randomIntegers = URandomIntegers();
    memcpy((void *)&map.randomIntegers, (void *)&map.random, sizeof map.random);
    map.seed = seed;
    map.size = grid;
    map.width = width;
    map.height = width;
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
    map.startMinX = map.startMinY = -2.0f;
    map.startMaxX = map.startMaxY = 2.0f;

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
        map.resourcePerPlayer[i] = i == kResourceFish ? 0 : 1 + (seed + i) % 3;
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

static int gDifferences;

static void Differ(const char *what, U32 x, U32 y)
{
    if (gDifferences++ < 5)
        printf("  %s differs at %u,%u\n", what, x, y);
}

template <class Grid>
static void CompareGrid(const char *what, Grid &a, Grid &b)
{
    for (U32 i = 0; i < a.size(); i++)
        for (U32 j = 0; j < a[i].size(); j++)
            if (memcmp(&a[i][j], &b[i][j], sizeof a[i][j]) != 0)
                Differ(what, i, j);
}

static void ComparePoints(const char *what, U32 index, std::vector<GE2DPoint> &a, std::vector<GE2DPoint> &b)
{
    if (a.size() != b.size())
        Differ(what, index, a.size());
    else
        for (U32 i = 0; i < a.size(); i++)
            if (memcmp(&a[i], &b[i], sizeof a[i]) != 0)
                Differ(what, index, i);
}

static void Compare(RandomMap &a, RandomMap &b)
{
    U32 i;

    if (memcmp(&a.random, &b.random, sizeof a.random) != 0)
        Differ("the floats' generator", a.random.GetSeed(), b.random.GetSeed());
    if (memcmp(&a.randomIntegers, &b.randomIntegers, sizeof a.randomIntegers) != 0)
        Differ("the integers' generator", 0, 0);
    CompareGrid("land", a.land, b.land);
    CompareGrid("flat", a.flat, b.flat);
    CompareGrid("heights", a.heights, b.heights);
    CompareGrid("occupied", a.occupied, b.occupied);
    for (i = 0; i < a.teams.size(); i++)
        ComparePoints("a team's positions", i, a.teams[i].positions, b.teams[i].positions);
    if (a.areas.size() != b.areas.size() || a.landPlayers != b.landPlayers) {
        Differ("the number of areas", a.areas.size(), b.areas.size());
        return;
    }
    for (i = 0; i < a.areas.size(); i++) {
        RandomMapLandArea &one = a.areas[i];
        RandomMapLandArea &other = b.areas[i];
        if (memcmp(&one.position, &other.position, sizeof one.position) != 0 || one.number != other.number
            || one.team != other.team || one.isNeutral != other.isNeutral || one.isOuter != other.isOuter
            || one.isPlaced != other.isPlaced)
            Differ("an area", i, 0);
        ComparePoints("an area's tiles", i, a.areas[i].tiles, b.areas[i].tiles);
        ComparePoints("an area's clumps", i, a.areas[i].clumps, b.areas[i].clumps);
        if (a.areas[i].radius != b.areas[i].radius || a.areas[i].tileCount != b.areas[i].tileCount)
            Differ("an area's size", i, 0);
    }
    if (a.flatClumps.size() != b.flatClumps.size())
        Differ("the number of clump lists", a.flatClumps.size(), b.flatClumps.size());
    else
        for (i = 0; i < a.flatClumps.size(); i++)
            if (a.flatClumps[i].size() != b.flatClumps[i].size())
                Differ("a clump list's size", i, 0);
            else
                for (U32 j = 0; j < a.flatClumps[i].size(); j++)
                    if (memcmp(&a.flatClumps[i][j], &b.flatClumps[i][j], sizeof(RandomMapClump)) != 0)
                        Differ("a clump", i, j);
    if (a.resources.size() != b.resources.size())
        Differ("the number of resources", a.resources.size(), b.resources.size());
    else
        for (i = 0; i < a.resources.size(); i++)
            // the kind is set for trees only
            if (memcmp(&a.resources[i].position, &b.resources[i].position, sizeof(GE2DPoint)) != 0
                || a.resources[i].type != b.resources[i].type
                || a.resources[i].type == kResourceTree && a.resources[i].kind != b.resources[i].kind)
                Differ("a resource", i, 0);
    ComparePoints("deep water", 0, a.deepWater, b.deepWater);
    if (a.startUnits.size() != b.startUnits.size())
        Differ("the number of units", a.startUnits.size(), b.startUnits.size());
    else
        for (i = 0; i < a.startUnits.size(); i++) {
            RandomMapUnit &one = a.startUnits[i];
            RandomMapUnit &other = b.startUnits[i];
            if (memcmp(&one, &other, 5 * sizeof(U32)) != 0 || one.isWorlds != other.isWorlds
                || one.isInRing != other.isInRing || one.isAbsolute != other.isAbsolute)
                Differ("a unit", i, 0);
        }
}

int main(int argc, char **argv)
{
    U32 seeds = argc > 1 ? atoi(argv[1]) : 50;
    U32 first = argc > 2 ? atoi(argv[2]) : 1;
    HMODULE original = LoadLibrary("Default.dll");
    U32 wrong = 0;
    U32 land = 0;
    U32 resources = 0;
    U32 units = 0;

    if (argc > 3 && atoi(argv[3]) == 24)
        _controlfp(_PC_24, _MCW_PC);    // as Direct3D sets it
    // reading a script does this, and it isn't exported: rmap:1001439b
    void (*resetOriginal)() = (void (*)())((char *)original + 0x1439b);
    setvbuf(stdout, 0, _IONBF, 0);
    if (original == 0) {
        printf("Default.dll doesn't load: %lu\n", GetLastError());
        return 2;
    }
    for (U32 seed = first; seed < first + seeds; seed++) {
        RandomMap &a = *MakeMap(seed);
        RandomMap &b = *MakeMap(seed);
        U32 i;
        resetOriginal();
        FUN_1001439b();
        gDifferences = 0;
        Compare(a, b);
        for (i = 0; i < sizeof kSteps / sizeof kSteps[0] && gDifferences == 0; i++) {
            Step theirs = (Step)GetProcAddress(original, kSteps[i].name);
            if (theirs == 0) {
                printf("no %s\n", kSteps[i].name);
                return 2;
            }
            // without deep water, the original crashes on this
            if (kSteps[i].ours == FUN_10002bc6 && !a.deepWater.empty())
                a.resourcePerPlayer[kResourceFish] = b.resourcePerPlayer[kResourceFish] = 1;
            U32 start = GetTickCount();
            S32 result = theirs(a);
            U32 middle = GetTickCount();
            if (kSteps[i].ours(b) != result)
                Differ("the result", 0, 0);
            U32 end = GetTickCount();
            if (end - start > 4000)
                printf("seed %u: %s took %u ms, ours %u ms\n", seed, kSteps[i].name, middle - start, end - middle);
            Compare(a, b);
        }
        for (U32 j = 0; j < a.areas.size(); j++)
            land += a.areas[j].tileCount;
        resources += a.resources.size();
        units += a.startUnits.size();
        if (gDifferences != 0) {
            printf("seed %u: %d differences after %s\n", seed, gDifferences, kSteps[i - 1].name);
            wrong++;
        }
    }
    printf("%u seeds, %u wrong (%u tiles of land, %u resources and trees, %u units)\n", seeds, wrong, land, resources,
           units);
    return wrong != 0;
}
