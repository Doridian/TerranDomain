// Runs the original Default.dll and src/rmap on the same input, step by step,
// and compares all they leave in the map, the random generators included.
// Built and run by tools/rmap_test.py.
#include "Maps.h"

#include <float.h>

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
