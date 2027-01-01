// Says what a generator leaves in a map after each step, as a checksum for each part of it: the same words from
// the original's machine code (print.cpp) and from the port (port/programs/maps.cpp), to compare.
#ifndef TESTS_RMAP_PRINT_H
#define TESTS_RMAP_PRINT_H

#include "Maps.h"

class Part {
public:
    Part(const char *name)
    {
        const char *shown = getenv("TD_PART");
        mName = name;
        mSum = 0x811c9dc5;
        mCount = 0;
        mIsShown = shown != 0 && strcmp(shown, name) == 0;
    }

    void Add(U32 word)
    {
        for (U32 i = 0; i < 4; i++)
            mSum = (mSum ^ (word >> i * 8 & 0xff)) * 0x1000193;
        mCount++;
        if (mIsShown)
            printf(" %08x", word);
    }
    // structs of nothing but numbers of 32 bits
    void AddWords(const void *words, U32 bytes)
    {
        for (U32 i = 0; i < bytes / sizeof(U32); i++) {
            U32 word;
            memcpy(&word, (const char *)words + i * sizeof(U32), sizeof word);
            Add(word);
        }
    }
    void AddPoint(const GE2DPoint &point)
    {
        float x = point.GetX();
        float y = point.GetY();
        AddWords(&x, sizeof x);
        AddWords(&y, sizeof y);
    }
    void AddPoints(const std::vector<GE2DPoint> &points)
    {
        Add(points.size());
        for (U32 i = 0; i < points.size(); i++)
            AddPoint(points[i]);
    }
    void Print() const { printf(" %s:%u:%08x", mName, mCount, mSum); }

private:
    const char *mName;
    U32 mSum;
    U32 mCount;
    bool mIsShown;              // TD_PART=heights: each word of that part, too
};

template <class List> static void PrintWords(const char *name, const List &list, U32 bytes)
{
    Part part(name);
    for (U32 i = 0; i < list.size(); i++)
        part.AddWords(&list[i], bytes);
    part.Print();
}

static void PrintMap(const RandomMap &map)
{
    U32 i;
    U32 j;

    Part fields("fields");
#ifdef PORT
    // as far as the original's struct goes: The Art of Conquest's come after it
    fields.AddWords(&map.start, ((const char *)&map.generateShallows - (const char *)&map.start) / 4 * 4 + 4);
#else
    fields.AddWords(&map.start, (const char *)(&map + 1) - (const char *)&map.start);
#endif
    fields.AddWords(map.resourcePlacementLimit, sizeof map.resourcePlacementLimit);
    fields.Print();
    Part random("random");
    random.AddWords(&map.random, sizeof map.random);
    random.AddWords(&map.randomIntegers, sizeof map.randomIntegers);
    random.Print();
    PrintWords("animals", map.availableAnimals, sizeof(S32));
    PrintWords("walls", map.walls, sizeof(RandomMapWall));
    PrintWords("terrains", map.terrains, sizeof(RandomMapTerrain));
    PrintWords("regions", map.terrainRegions, sizeof(RandomMapTerrainRegion));
    PrintWords("herds", map.herds, sizeof(RandomMapHerd));
    PrintWords("herdset", map.randomHerdSet, sizeof(S32));
    PrintWords("rings", map.ringResources, sizeof(RandomMapRingResource));
    PrintWords("forestset", map.availableForests, sizeof(S32));
    Part placements("placements");
    for (i = 0; i < map.herdPlacements.size(); i++) {
        placements.Add(map.herdPlacements[i].herd);
        placements.Add(map.herdPlacements[i].isPerPlayer);
        placements.Add(map.herdPlacements[i].isRandom);
    }
    placements.Print();
    Part forests("forests");
    for (i = 0; i < map.forests.size(); i++) {
        forests.Add(map.forests[i].id);
        forests.Add(map.forests[i].texture);
        for (j = 0; j < map.forests[i].trees.size(); j++)
            forests.Add(map.forests[i].trees[j]);
    }
    forests.Print();
    Part units("units");
    for (i = 0; i < map.startUnits.size(); i++) {
        const RandomMapUnit &unit = map.startUnits[i];
        units.AddWords(&unit, 4 * sizeof(U32));
        units.Add(unit.isWorlds);
        units.Add(unit.isInRing);
        units.Add(unit.isAbsolute);
        if (unit.isAbsolute)                // not set for the others
            units.Add(unit.field_10);
    }
    units.Print();
    Part land("land");
    Part flat("flat");
    Part occupied("occupied");
    Part heights("heights");
    for (i = 0; i < map.land.size(); i++)
        for (j = 0; j < map.land[i].size(); j++) {
            land.Add(map.land[i][j]);
            flat.Add(map.flat[i][j]);
            occupied.Add(map.occupied[i][j]);
            heights.AddWords(&map.heights[i][j], sizeof(float));
        }
    land.Print();
    flat.Print();
    occupied.Print();
    heights.Print();
    Part positions("positions");
    for (i = 0; i < map.teams.size(); i++)
        positions.AddPoints(map.teams[i].positions);
    positions.Print();
    Part areas("areas");
    for (i = 0; i < map.areas.size(); i++) {
        const RandomMapLandArea &area = map.areas[i];
        areas.AddPoints(area.tiles);
        areas.AddPoints(area.clumps);
        areas.AddPoint(area.position);
        areas.AddWords(&area.radius, sizeof(float));
        areas.Add(area.number);
        areas.Add(area.team);
        areas.Add(area.tileCount);
        areas.Add(area.isNeutral);
        areas.Add(area.isOuter);
        areas.Add(area.isPlaced);
    }
    areas.Print();
    Part clumps("clumps");
    for (i = 0; i < map.flatClumps.size(); i++)
        for (j = 0; j < map.flatClumps[i].size(); j++) {
            clumps.AddPoint(map.flatClumps[i][j].center);
            clumps.AddWords(&map.flatClumps[i][j].radius, sizeof(float));
        }
    clumps.Print();
    Part resources("resources");
    for (i = 0; i < map.resources.size(); i++) {
        resources.AddPoint(map.resources[i].position);
        resources.Add(map.resources[i].type);
        if (map.resources[i].type == kResourceTree)     // not set for the others
            resources.Add(map.resources[i].kind);
    }
    resources.Print();
    printf("\n");
}

// Three maps for each seed. A line for each step: the seed, which map, the step, its result, the parts.
static void PrintMaps(U32 seeds, U32 first, ReadScript read, const Step *steps)
{
    static const char *const kKinds[] = { "settings", "script", "keywords" };
    std::vector<UString> scripts = GetScripts();
    for (U32 map = 0; map < seeds * 3; map++) {
        U32 seed = first + map / 3;
        U32 kind = map % 3;
        const char *directory = kind == 1 ? "scripts\\" : ".\\";
        if (kind == 1 && scripts.empty())
            continue;
        RandomMap &made = kind == 0 ? *MakeMap(seed) : *MakeScriptMap(seed, directory);
        if (kind != 0) {
            UString script = kind == 2 ? UString("keywords") : scripts[seed % scripts.size()];
            S32 result = read(made, script);
            printf("%u %s read %d", seed, kKinds[kind], result);
            PrintMap(made);
            FinishScriptMap(made);
        } else
            // makes it forget the order of the last map's neutrals
            read(*MakeScriptMap(seed, ".\\"), "keywords");
        for (U32 i = 0; i < sizeof kSteps / sizeof kSteps[0]; i++) {
            if (strcmp(kSteps[i], "EERMPIMCreateFlatMap") == 0)
                ListWater(made);
            if (strcmp(kSteps[i], "EERMPIMGenerateShallows") == 0 && made.generateShallows
                && (S32)made.maxShallowConnectionsPerPlayer > 0 && !HasLand(made)) {
                printf("%u %s %s left out: no land, the original crashes\n", seed, kKinds[kind], kSteps[i] + 7);
                break;
            }
            S32 result = steps[i](made);
            printf("%u %s %s %d", seed, kKinds[kind], kSteps[i] + 7, result);
            PrintMap(made);
        }
    }
}

#endif
