#include "Areas.h"

#include <math.h>

#include "FlatClumps.h"
#include "IslandClumps.h"
#include "Points.h"
#include "Resources.h"
#include "Rounding.h"
#include "Tiles.h"
#include "TreeClumps.h"
#include "../lle/ErrorSystem.h"
#include "../lle/TMTimer.h"

#ifdef PORT
#include "../../port/Planets.h"

const float kMoonChaos = 0.8f;      // (our name)
#endif

S32 FUN_1000115e(RandomMap &map)
{
    std::vector<S32> added;
    std::vector<std::vector<S32> > radii;
    std::vector<EEFlatClumps *> clumps;
    U32 started = TMGetTime();
    U32 areas = map.areas.size();
    float ofOuter = map.outerNeutralPercentLand;
    float ofPlayers = 1.0f - map.outerNeutralPercentLand - map.innerNeutralPercentLand;
    float ofInner = map.innerNeutralPercentLand;
    float land = (KEPT)RoundUnsigned((KEPT)map.validTiles * map.percentLand);
    U32 playerTiles = RoundUnsigned(land * ofPlayers * map.playerPercentFlat
#ifdef PORT
                                    / (areas - map.numOuterNeutrals - map.numInnerNeutrals - map.numMoons));
#else
                                    / (areas - map.numOuterNeutrals - map.numInnerNeutrals));
#endif
    U32 innerTiles = RoundUnsigned(land * ofInner * map.innerNeutralPercentFlat / map.numInnerNeutrals);
    U32 outerTiles = RoundUnsigned(land * ofOuter * map.outerNeutralPercentFlat / map.numOuterNeutrals);

    clumps.resize(areas);
    radii.resize(areas);
    added.resize(areas);
    for (U32 i = 0; i < areas; i++) {
        URound(map.areas[i].position.GetX());   // the original has them, and uses them for nothing
        URound(map.areas[i].position.GetY());
        U32 count;
        U32 tiles;
        float chaos;
        if (!map.areas[i].isNeutral) {
            chaos = map.playerFlatChaos;
            count = map.playerFlatClumps;
            tiles = playerTiles;
#ifdef PORT
        } else if (map.areas[i].isMoon) {
            chaos = kMoonChaos;
            count = 1;
            tiles = map.moonSize * map.moonSize;
#endif
        } else if (!map.areas[i].isOuter) {
            chaos = map.innerNeutralFlatChaos;
            count = map.innerNeutralFlatClumps;
            tiles = innerTiles;
        } else {
            chaos = map.outerNeutralFlatChaos;
            count = map.outerNeutralFlatClumps;
            tiles = outerTiles;
        }
#ifdef PORT
        if (!map.planets.empty())
            tiles = RoundUnsigned(PlanetsGetLand(map, i) * (map.areas[i].isNeutral ? map.innerNeutralPercentFlat : map.playerPercentFlat));
#endif
        U32 tilesPerClump = tiles / count;
        S32 radius = URound((KEPT)sqrt((double)tilesPerClump));
        for (U32 j = 0; j < count; j++)
            radii[i].push_back(radius);
        EEFlatClumps *flat = new EEFlatClumps(map, radii[i], count, chaos, tiles, tilesPerClump, map.areas[i].number,
                                              map.areas[i].isNeutral);
        clumps[i] = flat;
        clumps[i]->Start(map.areas[i].position);
        flat->FUN_1000779b();
        added[i] = flat->FUN_10007783();
        delete flat;
    }
    ESDebugOut("CMUCreateFlatMap: time:     %6.2f s\n", (KEPT)(TMGetTime() - started) * 0.001f);
    for (U32 k = 0; k < added.size(); k++)
        ESDebugOut("CMUCreateFlatMap: P%d flat tiles:   %d\n", k, added[k]);
    added.clear();
    radii.clear();
    return 0;
}

S32 FUN_1000149a(RandomMap &map, LandClumpsFactory create, bool withPlayers, bool withNeutrals)
{
    std::vector<std::vector<S32> > radii;
    std::vector<EELandClumps *> clumps;

    TMGetTime();
    U32 areas = map.areas.size();
    if (map.flatClumps.empty())
        map.flatClumps.resize(areas);
    U32 players = 0;
    U32 i;
    for (i = 0; i < areas; i++)
        if (!map.areas[i].isNeutral)
            players++;

    float ofOuter = map.outerNeutralPercentLand;
    float ofPlayers = 1.0f - map.outerNeutralPercentLand - map.innerNeutralPercentLand;
    float ofInner = map.innerNeutralPercentLand;
    float land = (KEPT)RoundUnsigned((map.landfillPercentage + map.percentLand) * map.validTiles);
    U32 playerTiles = RoundUnsigned(land * ofPlayers / players);
    U32 innerTiles = RoundUnsigned(land * ofInner / map.numInnerNeutrals);
    U32 outerTiles = RoundUnsigned(land * ofOuter / map.numOuterNeutrals);

    clumps.resize(areas);
    radii.resize(areas);
    for (i = 0; i < areas; i++) {
        URound(map.areas[i].position.GetX());   // the original has them, and uses them for nothing
        URound(map.areas[i].position.GetY());
        U32 count;
        U32 tiles;
        float chaos;
        if (!map.areas[i].isNeutral) {
            chaos = map.playerLandChaos;
            count = map.playerLandClumps;
            tiles = playerTiles;
#ifdef PORT
        } else if (map.areas[i].isMoon) {
            chaos = kMoonChaos;
            count = 1;
            tiles = map.moonSize * map.moonSize;
#endif
        } else if (!map.areas[i].isOuter) {
            chaos = map.innerNeutralLandChaos;
            count = map.innerNeutralLandClumps;
            tiles = innerTiles;
        } else {
            chaos = map.outerNeutralLandChaos;
            count = map.outerNeutralLandClumps;
            tiles = outerTiles;
        }
#ifdef PORT
        if (!map.planets.empty())
            tiles = RoundUnsigned(PlanetsGetLand(map, i));
#endif
        S32 radius = URound((KEPT)sqrt((double)(tiles / count)));
        for (U32 j = 0; j < count; j++)
            radii[i].push_back(radius);
        clumps[i] = create(map, radii[i], i, count, chaos, tiles);
        clumps[i]->Start(map.areas[i].position);
    }

    U32 maxLoops = map.maxIterationsClumpGrowth * map.maxIterationsClumpGrowth;
    bool isGrowing = true;
    for (U32 loop = 0; loop < maxLoops && isGrowing; loop++) {
        isGrowing = false;
        for (i = 0; i < areas; i++)
            if ((withPlayers && !map.areas[i].isNeutral) || (withNeutrals && map.areas[i].isNeutral))
                isGrowing = clumps[i]->FUN_1000788f() || isGrowing;
    }

    for (i = 0; i < areas; i++)
        if ((withPlayers && !map.areas[i].isNeutral) || (withNeutrals && map.areas[i].isNeutral)) {
            map.areas[i].clumps.clear();
            for (U32 j = 0; j < clumps[i]->GetCount(); j++)
                if (clumps[i]->GetAdded(j) > 0)
                    map.areas[i].clumps.push_back(clumps[i]->GetCenter(j));
        }

    for (i = 0; i < areas; i++)
        if ((withPlayers && !map.areas[i].isNeutral) || (withNeutrals && map.areas[i].isNeutral)) {
            map.areas[i].tileCount = clumps[i]->FUN_10007783();
            map.areas[i].tiles = clumps[i]->GetTiles();
            if (!map.areas[i].isNeutral) {
                for (U32 j = 0; j < map.areas[i].tiles.size(); j++) {
                    float distance = map.areas[i].position.DistanceToSquared(map.areas[i].tiles[j]);
                    if (distance > map.areas[i].radius)
                        map.areas[i].radius = distance;
                }
                map.areas[i].radius = (KEPT)sqrt(map.areas[i].radius);
            }
        }

    for (i = 0; i < areas; i++)
        delete clumps[i];
    clumps.clear();
    radii.clear();
    TMGetTime();
    for (U32 k = 0; k < map.areas.size(); k++)
        ESDebugOut("::CMUCreateLandWaterMap: P%d tiles:   %d\n", k, map.areas[k].tileCount);
    return 0;
}

S32 FUN_10001b86(RandomMap &map)
{
    GE2DPoint position;
    GE2DPoint point;
    RandomMapRing ring;
    std::vector<S32> radii;
    std::vector<S32> added;
    U32 areas = map.areas.size();
    U32 x = 0;
    U32 y = 0;
    U32 total = 0;
    U32 started = TMGetTime();

    ESDebugOut("CMUCreateTrees start of function\n");
    if (map.availableForests.empty())
        return 0;
#ifdef PORT
    if (map.maxClumpsPerForest * map.forestsPerPlayer == 0)
        return 0;
#endif
    added.resize(map.areas.size());

    float ofOuter = map.outerNeutralPercentLand;
    float ofPlayers = 1.0f - map.outerNeutralPercentLand - map.innerNeutralPercentLand;
    float ofInner = map.innerNeutralPercentLand;
    float land = (KEPT)RoundUnsigned((KEPT)map.validTiles * map.percentLand);
    U32 playerTiles = RoundUnsigned(land * ofPlayers * map.playerTreePercentage
#ifdef PORT
                                    / (areas - map.numOuterNeutrals - map.numInnerNeutrals - map.numMoons));
#else
                                    / (areas - map.numOuterNeutrals - map.numInnerNeutrals));
#endif
    U32 innerTiles = RoundUnsigned(land * ofInner * map.innerNeutralTreePercentage / map.numInnerNeutrals);
    U32 outerTiles = RoundUnsigned(land * ofOuter * map.outerNeutralTreePercentage / map.numOuterNeutrals);
    float chaos = map.forestChaosLevel;

    for (U32 i = 0; i < map.areas.size(); i++) {
        U32 count = map.maxClumpsPerForest;
        U32 forests = map.forestsPerPlayer;
#ifdef PORT
        if (map.areas[i].isMoon)
            continue;
#endif
        U32 tilesPerClump;
        if (!map.areas[i].isNeutral)
            tilesPerClump = playerTiles / (forests * count);
        else if (!map.areas[i].isOuter)
            tilesPerClump = innerTiles / (forests * count);
        else
            tilesPerClump = outerTiles / (forests * count);
#ifdef PORT
        if (!map.planets.empty())
            tilesPerClump = RoundUnsigned(PlanetsGetLand(map, i) * (map.areas[i].isNeutral ? map.innerNeutralTreePercentage : map.playerTreePercentage)
                                          / (forests * count));
#endif
        if (tilesPerClump == 0)
            tilesPerClump = 1;
        U32 tiles = tilesPerClump * count;
        S32 radius = URound((KEPT)sqrt((double)tilesPerClump));

        // the forests are around the land's clumps, in steps through them
        U32 centers = map.areas[i].clumps.size();
        if (centers == 0)
            continue;
        U32 step;
        if (centers > forests)
            step = centers / forests + 1;
        else if (centers < forests)
            step = forests / centers + 1;
        else
            step = 1;
        U32 center = 0;
        for (U32 forest = 0; forest < forests; forest++) {
            radii.clear();
            for (U32 j = 0; j < count; j++)
                radii.push_back(radius);
            EETreeClumps *trees = new EETreeClumps(map, map.occupied, chaos, count, tiles, tilesPerClump, radii,
                                                   map.areas[i].number, map.areas[i].isNeutral);
            bool isFound = false;
            ring.inner = map.forestFreeRadius;
            ring.outer = ring.inner + ring.inner;
            ring.center = map.areas[i].clumps[center];
            center = (center + step) % centers;
            float angle = map.random.Generate() * 6.2831855f;
            U32 loop;
            for (loop = 0; loop < map.maxTreeLoopCount && !isFound; loop++) {
                FUN_1000b045(map.random, ring, point, angle);
                x = RoundUnsigned(point.GetX());
                y = RoundUnsigned(point.GetY());
                if (FUN_10002139(map.valid, x, y) && FUN_100140e6(map, kResourceTree, x, y)) {
                    isFound = true;
                    position.SetX((KEPT)x);
                    position.SetY((KEPT)y);
                }
            }
            if (isFound) {
                trees->Start(position);
                trees->FUN_1000779b();
                trees->FUN_10007783();      // the original has it, and uses it for nothing
                total += trees->FUN_10007783();
                added[i] += trees->FUN_10007783();
            } else {
                ESDebugOut("CMUCreateTrees could not locate a center for");
                ESDebugOut(" [CMU] the tree clumps in %d iterations for treeClump %d\n", loop, forest);
                ESDebugOut("CMUCreateTrees center(%d,%d) point (%d,%d) innerR = %6.2f outerR = %6.2f\n",
                           URound(ring.center.GetX()), URound(ring.center.GetY()), x, y, ring.inner, ring.outer);
            }
            delete trees;
        }
    }
    ESDebugOut("CMUCreateTrees: %d trees in time:     %6.2f s\n", total, (KEPT)(TMGetTime() - started) * 0.001f);
    for (U32 k = 0; k < added.size(); k++)
        ESDebugOut("CMUCreateTrees: P%d trees:   %d\n", k, added[k]);
    return 0;
}

bool FUN_10002139(const BoolGrid &valid, U32 x, U32 y)
{
    return x < valid.size() && y < valid.size() && valid[x][y];
}

EELandClumps *FUN_10006fd5(RandomMap &map, std::vector<S32> &radii, U32 area, U32 count, float chaos, U32 tiles)
{
    U32 tilesPerClump = tiles / count;

    if (map.riverWidth == 0)
        return new EELandClumps(map, map.occupied, radii, count, chaos, tiles, tilesPerClump, area,
                                map.areas[area].isNeutral);
    return new EEIslandClumps(map, map.occupied, radii, count, chaos, tiles, tilesPerClump, area,
                              map.areas[area].isNeutral, map.teamGrowth);
}
