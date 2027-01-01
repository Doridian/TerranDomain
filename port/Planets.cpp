#include "Planets.h"

#include <math.h>
#include <string.h>

#include <vector>

#include "../src/common/RandomMap.h"
#include "../src/lle/UMath.h"

const U32 kMostPlanets = 5;
const float kRim = 4.0f;            // how wide the land along the edge is
const float kSmallest = 0.84f;      // of the room that a planet has
const float kLargest = 0.94f;
const float kGap = 3.0f;            // between a planet and the map's edge, and half of that between two

// The playable map is a square that stands on its corner. As large as they can be in a square from -1 to 1:
static const struct {
    float mRadius;
    float mCenters[kMostPlanets][2];
} kLayouts[kMostPlanets] = {
    { 1.0f, { { 0.0f, 0.0f } } },
    { 0.5858f, { { -0.4142f, -0.4142f }, { 0.4142f, 0.4142f } } },
    { 0.5087f, { { -0.4913f, -0.4913f }, { 0.4913f, -0.2280f }, { -0.2280f, 0.4913f } } },
    { 0.5f, { { -0.5f, -0.5f }, { 0.5f, -0.5f }, { 0.5f, 0.5f }, { -0.5f, 0.5f } } },
    { 0.4142f, { { -0.5858f, -0.5858f }, { 0.5858f, -0.5858f }, { 0.5858f, 0.5858f }, { -0.5858f, 0.5858f }, { 0.0f, 0.0f } } },
};

// So many starts have room on a planet of this radius, each so far from the others and from the edge
const float kApart = 9.0f;
const float kFromEdge = 7.0f;

// Around the middle, in one ring as long as there's room, else in several
static void Place(RandomMap &map, U32 planet, const std::vector<U32> &areas)
{
    const RandomMapPlanet &on = map.planets[planet];
    float away = on.radius * (areas.size() == 1 ? 0.25f : areas.size() < 4 ? 0.5f : 0.58f);
    U32 left = areas.size();
    U32 next = 0;
    if (left > 1 && 6.2831855f * away / left < kApart)
        away = on.radius - kFromEdge;
    while (left != 0) {
        if (away < 1.0f)
            away = 0.0f;
        U32 room = away == 0.0f ? left : (U32)UMFloor(6.2831855f * away / kApart);
        U32 here = room == 0 ? 1 : room < left ? room : left;
        bool isTight = here == room;
        float first = map.random.Generate() * 6.2831855f;
        for (U32 i = 0; i < here; i++) {
            float angle = first + (i + (isTight ? 0.0f : (map.random.Generate() - 0.5f) * 0.2f)) * 6.2831855f / here;
            RandomMapLandArea &area = map.areas[areas[next++]];
            area.planet = planet;
            float across = UMCos(angle);
            float up = UMSin(angle);
            area.position = GE2DPoint(on.center.GetX() + across * away, on.center.GetY() + up * away);
        }
        left -= here;
        away -= kApart;
    }
}

static U32 GetRoom(float radius)
{
    U32 room = 0;
    for (float away = radius - kFromEdge; away >= 0.0f; away -= kApart)
        room += away < 1.0f ? 1 : (U32)UMFloor(6.2831855f * away / kApart);
    return room;
}

static float GetRadius(const RandomMap &map, U32 count, float part)
{
    return kLayouts[count - 1].mRadius * map.mapRadius * 0.70710678f * part - kGap;
}

void PlanetsLay(RandomMap &map)
{
    U32 count = map.numPlanets < kMostPlanets ? map.numPlanets : kMostPlanets;
    // fewer and larger ones for many players on a small map
    while (count > 1 && GetRoom(GetRadius(map, count, kSmallest)) * count < map.areas.size() + count)
        count--;
    const auto &layout = kLayouts[count - 1];
    bool isTurned = map.randomIntegers.Generate(0, 1) != 0;
    float x = map.randomIntegers.Generate(0, 1) != 0 ? 1.0f : -1.0f;
    float y = map.randomIntegers.Generate(0, 1) != 0 ? 1.0f : -1.0f;
    U32 i;

    map.planets.clear();
    for (i = 0; i < count; i++) {
        float u = layout.mCenters[i][isTurned] * x;
        float v = layout.mCenters[i][!isTurned] * y;
        RandomMapPlanet planet;
        planet.center = GE2DPoint(map.moonRing.center.GetX() + (u - v) * 0.5f * map.mapRadius,
                                  map.moonRing.center.GetY() + (u + v) * 0.5f * map.mapRadius);
        planet.radius = GetRadius(map, count, map.random.Generate(kSmallest, kLargest));
        map.planets.push_back(planet);
    }

    // a team stays together, where the fewest are; which planet is the first is drawn
    std::vector<std::vector<U32> > on(count);
    U32 from = map.randomIntegers.Generate(0, count - 1);
    for (i = 0; i < map.teams.size(); i++) {
        U32 best = from;
        for (U32 j = 1; j < count; j++)
            if (on[(from + j) % count].size() < on[best].size())
                best = (from + j) % count;
        for (U32 j = 0; j < map.teams[i].players.size(); j++)
            on[best].push_back(map.teams[i].players[j] - 1);
    }
    U32 next = 0;
    for (i = 0; i < map.areas.size(); i++)
        if (map.areas[i].isNeutral)
            on[next++ % count].push_back(i);
    for (i = 0; i < count; i++)
        Place(map, i, on[i]);
}

const float kLeastLand = 220.0f;    // what a player starts with has to be on dry land

float PlanetsGetLand(const RandomMap &map, U32 area)
{
    U32 planet = map.areas[area].planet;
    U32 count = 0;
    for (const RandomMapLandArea &other : map.areas)
        count += other.planet == planet;
    float radius = map.planets[planet].radius;
    float land = map.percentLand * 3.1415927f * radius * radius / count;
    return !map.areas[area].isNeutral && land < kLeastLand ? kLeastLand : land;
}

void PlanetsAddRims(RandomMap &map)
{
    for (U32 x = 0; x < map.size; x++)
        for (U32 y = 0; y < map.size; y++) {
            if (!map.valid[x][y])
                continue;
            GE2DPoint point((float)x, (float)y);
            U32 planet = map.GetPlanet(x, y);
            float inside = map.planets[planet].radius - point.DistanceTo(map.planets[planet].center);
            if (inside < 0.0f)
                map.land[x][y] = 0;
            else if (inside <= kRim && map.land[x][y] == 0)
                map.land[x][y] = kNeutralOwner + planet;
        }
}

// What both have in common. What it includes is The Art of Conquest's: what its planets are made of, its forests and what a player
// starts with.
#define COMMON \
    "IsSpaceMap true\n" \
    "UseMapGenerator \"Default\"\n" \
    "#include \"Common\\Common Conditions\"\n" \
    "#include \"Common\\Planet Terrain Painting\"\n" \
    "#include \"Common\\Planet Initial Units\"\n" \
    "#include \"Common\\Planet Forests\"\n" \
    "MapCharacteristics (PlanetsMap)\n" \
    "MinIntElevation -8\n" \
    "MaxIntElevation 8\n" \
    "InitialElevation 0\n" \
    "FlatElevation 0\n" \
    "ElevationScale 0.7\n" \
    "HeightMapChaos 15\n" \
    "LandElevationThreshold 0\n" \
    "PercentLand 0.55\n" \
    "WaterBorder 3\n" \
    "RiverWidth 0\n" \
    "TeamGrowth false\n" \
    "CoastalToDeeperWaterPercentage 1.0\n" \
    "ShallowsElevation -1\n" \
    "ShallowsWidth 4\n" \
    "MaxShallowConnectionsPerPlayer 1\n" \
    "GenerateShallows false\n" \
    "PlayerInnerRadius 0.5\n" \
    "PlayerOuterRadius 0.8\n" \
    "PlayerPercentFlat 0.7\n" \
    "PlayerTreePercentage 0.06\n" \
    "PlayerLandChaos 0.7\n" \
    "PlayerLandClumps 2\n" \
    "PlayerFlatChaos 0.8\n" \
    "PlayerFlatClumps 2\n" \
    "MaxAngleBetweenTeamMembers 75.0\n" \
    "MinimumStartPositionToMapEdge 2\n" \
    "OuterPushFromMapCenter 0\n" \
    "InnerPushFromMapCenter 0\n" \
    "NeutralInnerRadius 0.05\n" \
    "NeutralOuterRadius 0.6\n" \
    "InnerNeutralPercentLand 0.3\n" \
    "InnerNeutralPercentFlat 0.5\n" \
    "InnerNeutralTreePercentage 0.06\n" \
    "InnerNeutralLandChaos 0.85\n" \
    "InnerNeutralLandClumps 2\n" \
    "InnerNeutralFlatChaos 0.8\n" \
    "InnerNeutralFlatClumps 2\n" \
    "NumOuterNeutrals 0\n" \
    "MaxResourceElevation 2\n" \
    "ResourceToEdgeDistance 1\n" \
    "ResourceToWaterDistance 2\n" \
    "ResourcePlacementLimit (Gold, 8, 24)\n" \
    "ResourcePlacementLimit (Steel, 8, 24)\n" \
    "ResourcePlacementLimit (Stone, 8, 24)\n" \
    "ResourcePlacementLimit (Berry, 4, 9)\n" \
    "ResourcePlacementLimit (Fish, 1, 75)\n" \
    "ResourcePlacementLimit (Tree, 4, 9)\n" \
    "ResourcePerPlayer (Berry, 2)\n" \
    "ResourcePerPlayer (Gold, 3)\n" \
    "ResourcePerPlayer (Steel, 3)\n" \
    "ResourcePerPlayer (Stone, 2)\n" \
    "ResourcePerPlayer (Tree, 3)\n" \
    "ResourcePerPlayer (Fish, 5)\n" \
    "ResourcePerNeutralLand (Gold, 3)\n" \
    "ResourcePerNeutralLand (Steel, 3)\n" \
    "ResourcePerNeutralLand (Stone, 1)\n" \
    "ForestFreeRadius 8.0\n" \
    "ForestsPerPlayer 4\n" \
    "ForestChaosLevel 0.1\n" \
    "MaxClumpsPerForest 3\n" \
    "MaximumTreesPerClump 10000\n" \
    "MaxTreeLoopCount 200\n" \
    "ConvergentSampleSize 32\n" \
    "ConvergentThreshold 1.0\n" \
    "MaxIterationsClumpGrowth 400\n" \
    "MaxLoopCount 200\n" \
    "FilterHeightMap false\n" \
    "TestingLandDistribution false\n"

const PlanetsScript kPlanetsScripts[] = {
    { "Ocean Planets", COMMON
      "#if IsTinyMap\n"
      "NumPlanets 2\n"
      "NumInnerNeutrals 2\n"
      "#elif IsSmallMap\n"
      "NumPlanets 3\n"
      "NumInnerNeutrals 3\n"
      "#elif IsMediumMap\n"
      "NumPlanets 3\n"
      "NumInnerNeutrals 3\n"
      "#elif IsLargeMap\n"
      "NumPlanets 4\n"
      "NumInnerNeutrals 4\n"
      "#else\n"
      "NumPlanets 5\n"
      "NumInnerNeutrals 5\n"
      "#endif\n" },
    { "Twin Planets", COMMON
      "NumPlanets 2\n"
      "NumInnerNeutrals 4\n" },
};
const U32 kPlanetsScriptCount = sizeof kPlanetsScripts / sizeof kPlanetsScripts[0];

const char *PlanetsFindScript(const char *name)
{
    for (const PlanetsScript &script : kPlanetsScripts)
        if (strcmp(script.mName, name) == 0)
            return script.mText;
    return NULL;
}
