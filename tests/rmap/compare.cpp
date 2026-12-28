// Runs the original Default.dll and src/rmap on the same input, step by step,
// and compares all they leave in the map, the random generators included.
// Built and run by tools/rmap_test.py.
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "../../src/common/RandomMap.h"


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

template <class List>
static void CompareList(const char *what, List &a, List &b, U32 bytes)
{
    if (a.size() != b.size())
        Differ(what, a.size(), b.size());
    else
        for (U32 i = 0; i < a.size(); i++)
            if (memcmp(&a[i], &b[i], bytes) != 0)
                Differ(what, i, 0);
}

static void Compare(RandomMap &a, RandomMap &b)
{
    U32 i;

    for (i = (char *)&a.start - (char *)&a; i < sizeof a; i += sizeof(U32))
        if (memcmp((char *)&a + i, (char *)&b + i, sizeof(U32)) != 0)
            Differ("the field at", i, 0);
    CompareList("an available animal", a.availableAnimals, b.availableAnimals, sizeof(S32));
    if (memcmp(a.resourcePlacementLimit, b.resourcePlacementLimit, sizeof a.resourcePlacementLimit) != 0)
        Differ("a resource's limits", 0, 0);
    CompareList("a wall", a.walls, b.walls, sizeof(RandomMapWall));
    CompareList("a terrain", a.terrains, b.terrains, sizeof(RandomMapTerrain));
    CompareList("a terrain region", a.terrainRegions, b.terrainRegions, sizeof(RandomMapTerrainRegion));
    CompareList("a herd", a.herds, b.herds, sizeof(RandomMapHerd));
    CompareList("a random herd", a.randomHerdSet, b.randomHerdSet, sizeof(S32));
    CompareList("a herd's placement", a.herdPlacements, b.herdPlacements, 6);
    CompareList("a ring resource", a.ringResources, b.ringResources, sizeof(RandomMapRingResource));
    CompareList("an available forest", a.availableForests, b.availableForests, sizeof(S32));
    if (a.forests.size() != b.forests.size())
        Differ("the number of forests", a.forests.size(), b.forests.size());
    else
        for (i = 0; i < a.forests.size(); i++) {
            CompareList("a forest's trees", a.forests[i].trees, b.forests[i].trees, sizeof(S32));
            if (a.forests[i].id != b.forests[i].id || a.forests[i].texture != b.forests[i].texture)
                Differ("a forest", i, 0);
        }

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
    ComparePoints("water", 0, a.water, b.water);
    if (a.startUnits.size() != b.startUnits.size())
        Differ("the number of units", a.startUnits.size(), b.startUnits.size());
    else
        for (i = 0; i < a.startUnits.size(); i++) {
            RandomMapUnit &one = a.startUnits[i];
            RandomMapUnit &other = b.startUnits[i];
            if (memcmp(&one, &other, 4 * sizeof(U32)) != 0 || one.isAbsolute && one.field_10 != other.field_10
                || one.isWorlds != other.isWorlds
                || one.isInRing != other.isInRing || one.isAbsolute != other.isAbsolute)
                Differ("a unit", i, 0);
        }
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
    return scripts;
}

static bool HasLand(const RandomMap &map)
{
    for (U32 i = 0; i < map.areas.size(); i++)
        if (map.areas[i].tiles.size() != 0)
            return true;
    return false;
}

int main(int argc, char **argv)
{
    U32 seeds = argc > 1 ? atoi(argv[1]) : 50;
    U32 first = argc > 2 ? atoi(argv[2]) : 1;
    HMODULE original = LoadLibrary("Default.dll");
    // rmap_test.py --prove: a changed one, which the first difference is enough for
    const char *name = argc > 4 ? argv[4] : "ours.dll";
    HMODULE ours = LoadLibrary(name);
    U32 wrong = 0;
    U32 land = 0;
    U32 resources = 0;
    U32 units = 0;
    U32 values = 0;

    if (argc > 3 && atoi(argv[3]) == 24)
        _controlfp(_PC_24, _MCW_PC);    // as Direct3D sets it
    setvbuf(stdout, 0, _IONBF, 0);
    if (original == 0 || ours == 0) {
        printf("%s doesn't load: %lu\n", original == 0 ? "Default.dll" : name, GetLastError());
        return 2;
    }
    ReadScript readOriginal = (ReadScript)GetProcAddress(original, "EERMPIMSetRandomMapValues");
    ReadScript readOurs = (ReadScript)GetProcAddress(ours, "EERMPIMSetRandomMapValues");
    std::vector<UString> scripts = GetScripts();
    // each seed: a made-up map, one of the game's scripts, our script
    for (U32 map = 0; map < seeds * 3 && (argc <= 4 || wrong == 0); map++) {
        U32 seed = first + map / 3;
        bool isOurs = map % 3 == 2;
        bool isScript = map % 3 != 0;
        const char *directory = isOurs ? ".\\" : "scripts\\";
        if (map % 3 == 1 && scripts.empty())
            continue;
        RandomMap &a = isScript ? *MakeScriptMap(seed, directory) : *MakeMap(seed);
        RandomMap &b = isScript ? *MakeScriptMap(seed, directory) : *MakeMap(seed);
        U32 i;
        gDifferences = 0;
        if (isScript) {
            UString script = isOurs ? UString("keywords") : scripts[seed % scripts.size()];
            if (readOriginal(a, script) != readOurs(b, script))
                Differ("the result", 0, 0);
            Compare(a, b);
            if (gDifferences != 0)
                printf("seed %u: %d differences after %s\n", seed, gDifferences, (const char *)script);
            if (gDifferences != 0) {
                wrong++;
                continue;
            }
            values += a.startUnits.size() + a.forests.size() + a.ringResources.size() + a.herds.size();
            FinishScriptMap(a);
            FinishScriptMap(b);
        } else {
            // makes them forget the order of the last map's neutrals
            readOriginal(*MakeScriptMap(seed, ".\\"), "keywords");
            readOurs(*MakeScriptMap(seed, ".\\"), "keywords");
        }
        Compare(a, b);
        for (i = 0; i < sizeof kSteps / sizeof kSteps[0] && gDifferences == 0; i++) {
            Step theirs = (Step)GetProcAddress(original, kSteps[i]);
            Step our = (Step)GetProcAddress(ours, kSteps[i]);
            if (theirs == 0 || our == 0) {
                printf("no %s\n", kSteps[i]);
                return 2;
            }
            if (strcmp(kSteps[i], "EERMPIMCreateFlatMap") == 0) {
                ListWater(a);
                ListWater(b);
            }
            if (strcmp(kSteps[i], "EERMPIMGenerateShallows") == 0 && a.generateShallows
                && (S32)a.maxShallowConnectionsPerPlayer > 0 && !HasLand(a)) {
                printf("seed %u: no land at all, the original crashes in %s: left out\n", seed, kSteps[i]);
                break;
            }
            U32 start = GetTickCount();
            S32 result = theirs(a);
            U32 middle = GetTickCount();
            if (our(b) != result)
                Differ("the result", 0, 0);
            U32 end = GetTickCount();
            if (end - start > 4000)
                printf("seed %u: %s took %u ms, ours %u ms\n", seed, kSteps[i], middle - start, end - middle);
            Compare(a, b);
        }
        for (U32 j = 0; j < a.areas.size(); j++)
            land += a.areas[j].tileCount;
        resources += a.resources.size();
        units += a.startUnits.size();
        if (gDifferences != 0) {
            printf("seed %u: %d differences after %s\n", seed, gDifferences, kSteps[i - 1]);
            wrong++;
        }
    }
    printf("%u seeds, %u wrong (%u things from scripts, %u tiles of land, %u resources and trees, %u units)\n", seeds, wrong, values, land, resources,
           units);
    return wrong != 0;
}
