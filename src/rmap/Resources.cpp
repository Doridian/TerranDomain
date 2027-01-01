#include "Resources.h"
#include "../common/Fixes.h"

#include <math.h>

#include "Points.h"
#include "Rounding.h"
#include "Tiles.h"
#include "../common/Spend.h"

static std::vector<S32> gNeutralOrder;  // indices of areas
static U32 gNeutral;                    // the next in it, goes on past its end

bool FUN_10013fbd(const RandomMap &map, U32 x, U32 y)
{
    if (FUN_10002139(map.valid, x, y) && FUN_10002139(map.valid, x, y + 1) && FUN_10002139(map.valid, x + 1, y)
        && FUN_10002139(map.valid, x + 1, y + 1)) {
        const std::vector<float> &column = map.heights[x];
        float next = column[y];
        KEPT least = next;
        float greatest = next;

        next = map.heights[x + 1][y];
        if (next < least)
            least = next;
        else if (next > greatest)
            greatest = next;
        next = map.heights[x][y + 1];
        if (next < least)
            least = next;
        else if (next > greatest)
            greatest = next;
        next = map.heights[x + 1][y + 1];
        if (next < least)
            least = next;
        else if (next > greatest)
            greatest = next;
        if (greatest - least > map.elevationUnit)
            return true;
    }
    return false;
}

U32 FUN_10014307(const RandomMap &map, U32 x, U32 y, U32 distance)
{
    U32 size = map.valid.size();
    U32 fromX = x - distance;
    U32 toX = x + distance;
    U32 fromY = y - distance;
    U32 toY = y + distance;
    U32 steep = 0;

    if (fromX >= size)
        fromX = 0;
    if (fromY >= size)
        fromY = 0;
    if (toX >= size)
        toX = size - 1;
    if (toY >= size)
        toY = size - 1;
    for (U32 i = fromX; i <= toX; i++)
        for (U32 j = fromY; j <= toY; j++)
            if (FUN_10013fbd(map, i, j))
                steep++;
    return steep;
}

// Land, not too high, flat, away from water and the map's edge, and nobody's
// start position. Trees may be higher up than the others.
bool FUN_100140e6(const RandomMap &map, S32 type, U32 x, U32 y)
{
    bool isPossible = true;

    for (U32 i = 0; i < map.areas.size() && isPossible; i++) {
        if (FloorUnsigned(map.areas[i].position.GetX()) == x && FloorUnsigned(map.areas[i].position.GetY()) == y)
            isPossible = false;
        else
            isPossible = true;
    }
    if (isPossible) {
#ifdef PORT
        // nothing grows on a moon, nor on a planet that has no kind of forest
        if (type == kResourceTree
            && ((map.land[x][y] & kMoonOwner) != 0 || map.GetClimate(x, y) >= map.availableForests.size()))
            return false;
#endif
        if (type == kResourceTree)
            isPossible = !map.occupied[x][y] && map.heights[x][y] <= map.maxTreeElevation
                && map.heights[x][y] >= map.landElevationThreshold
                && !FUN_10013628(map.valid, x, y, map.resourceToEdgeDistance)
                && !FUN_100134b4(map.valid, map.land, x, y, map.resourceToWaterDistance)
                && FUN_10014307(map, x, y, 1) == 0;
        else
            isPossible = !map.occupied[x][y] && map.heights[x][y] <= map.maxResourceElevation
                && map.heights[x][y] >= map.landElevationThreshold
                && !FUN_10013628(map.valid, x, y, map.resourceToEdgeDistance)
                && !FUN_100134b4(map.valid, map.land, x, y, map.resourceToWaterDistance)
                && FUN_10014307(map, x, y, 1) == 0;
    }
    return isPossible;
}

bool FUN_100151f9(const RandomMap &map, U32 x, U32 y)
{
    U32 size = map.size;
#ifdef PORT
    if (map.IsSpace(x, y))
        return false;
#endif

    if (!map.occupied[x][y] && map.heights[x][y] < map.landElevationThreshold - map.elevationUnit * 2.0f && x + 1 < size
        && map.valid[x + 1][y] && y + 1 < size && map.valid[x][y + 1] && map.valid[x + 1][y + 1]
        && !FUN_10013628(map.valid, x, y, 1))
        return true;
    return false;
}

#ifdef PORT
// Gold and iron on the moons: aoc rmap:100170a8
static void PlaceMoonResources(RandomMap &map)
{
    for (U32 i = 0; i < map.areas.size(); i++) {
        const RandomMapLandArea &area = map.areas[i];
        if (!area.isMoon || area.tileCount == 0)
            continue;
        U32 count = 0;
        for (U32 tries = 0; tries < map.moonResources * 64 && count < map.moonResources; tries++) {
            RandomMapResource resource;
            resource.position = area.tiles[map.randomIntegers.Generate(0, area.tileCount - 1)];
            U32 x = FloorUnsigned(resource.position.GetX());
            U32 y = FloorUnsigned(resource.position.GetY());
            if (FUN_10013628(map.valid, x, y, 1) || FUN_100134b4(map.valid, map.land, x, y, 1) || map.occupied[x][y])
                continue;
            resource.type = map.random.Generate() < 0.5f ? kResourceGold : kResourceSteel;
            resource.kind = 0;
            map.resources.push_back(resource);
            FUN_1001376f(map.occupied, x, y, 4);
            count++;
        }
    }
}
#endif

S32 FUN_10002bc6(RandomMap &map)
{
    PlacedPoints placed;
    U32 i;

    placed.resize(map.areas.size());
    for (i = 0; i < map.areas.size(); i++)
        placed[i].push_back(map.areas[i].position);
#ifdef PORT
    PlaceMoonResources(map);
#endif
    for (i = 0; i < kResourceTypes; i++)
        FUN_10014aad(map, placed, i);
    FUN_1001568e(map, placed);
    FUN_100143ad(map, placed);
    return 0;
}

// Up to the herd's count, on tiles in the square drawn at random.
void FUN_10013c13(RandomMap &map, PlacedPoints &placed, const RandomMapHerd &herd, U32 x, U32 y, U32 distance, U32 area)
{
    PointList tiles;
    U32 size = map.size;
    U32 fromX = x - distance;
    U32 toX = x + distance;
    U32 fromY = y - distance;
    U32 toY = y + distance;
    U32 steep = 0;

    if (fromX >= size)
        fromX = 0;
    if (fromY >= size)
        fromY = 0;
    if (toX >= size)
        toX = size - 1;
    if (toY >= size)
        toY = size - 1;
    for (U32 i = fromX; i <= toX; i++)
        for (U32 j = fromY; j <= toY; j++)
            if (map.valid[i][j] && !map.occupied[i][j] && !FUN_10013fbd(map, i, j))
                tiles.push_back(GE2DPoint((KEPT)i + 0.5f, (KEPT)j + 0.5f));
    U32 count = herd.count;
    if (tiles.size() < count)
        count = tiles.size();
    for (; count != 0; count--) {
        S32 tile = map.randomIntegers.Generate(0, tiles.size() - 1);
        FUN_10013db2(map, placed, herd, tiles[tile], area);
        tiles.erase(tiles.begin() + tile);
    }
}

void FUN_10013db2(RandomMap &map, PlacedPoints &placed, const RandomMapHerd &herd, const GE2DPoint &point, U32 area)
{
    GE2DPoint nearest;
    RandomMapUnit unit;
    U32 x = FloorUnsigned(point.GetX() - 2.0f);
    U32 y = FloorUnsigned(point.GetY() - 2.0f);

    unit.angle = map.random.Generate() * 6.2831855f - 3.1415927f;
    unit.x = (map.random.Generate() - 0.5f) * 0.75f + point.GetX();
    unit.y = (map.random.Generate() - 0.5f) * 0.75f + point.GetY();
    unit.unit = herd.animal;
    unit.field_10 = area;
    unit.isWorlds = true;
    unit.isInRing = false;
    unit.isAbsolute = true;
    map.startUnits.push_back(unit);
    FUN_1001376f(map.occupied, x, y, 4);
    nearest = placed[area][0];
    for (U32 i = 0; i < placed[area].size(); i++) {
        float distance = point.DistanceToSquared(placed[area][i]);
        if (distance <= point.DistanceToSquared(nearest))
            nearest = placed[area][i];
    }
    FUN_100137d2(map.occupied, point, nearest, 0.75f);
    placed[area].push_back(point);
}

void FUN_100143ad(RandomMap &map, PlacedPoints &placed)
{
    for (U32 i = 0; i < map.herdPlacements.size(); i++) {
        RandomMapHerdPlacement placement = map.herdPlacements[i];
        U32 j;
        if (placement.isPerPlayer) {
            for (U32 area = 0; area < map.areas.size(); area++) {
                if (map.areas[area].isNeutral)
                    continue;
                if (placement.isRandom) {
                    S32 random = map.randomIntegers.Generate(0, map.randomHerdSet.size() - 1);
                    for (j = 0; j < map.herds.size(); j++)
                        if (map.herds[j].id == map.randomHerdSet[random]) {
                            FUN_10014934(map, placed, map.herds[j], area);
                            break;
                        }
                } else {
                    for (j = 0; j < map.herds.size(); j++)
                        if (map.herds[j].id == placement.herd) {
                            FUN_10014934(map, placed, map.herds[j], area);
                            break;
                        }
                }
            }
        } else if (placement.isRandom) {
            S32 herd = map.randomHerdSet[map.randomIntegers.Generate(0, map.randomHerdSet.size() - 1)];
            for (j = 0; j < map.herds.size(); j++)
                if (map.herds[j].id == herd) {
                    FUN_10014634(map, placed, map.herds[j]);
                    break;
                }
        } else {
            for (j = 0; j < map.herds.size(); j++)
                if (map.herds[j].id == placement.herd) {
                    FUN_10014634(map, placed, map.herds[j]);
                    break;
                }
        }
    }
}

void FUN_1001439b()
{
    gNeutralOrder.clear();
    gNeutral = 0;
}

void FUN_10014634(RandomMap &map, PlacedPoints &placed, const RandomMapHerd &herd)
{
    GE2DPoint tile;
    KEPT count = herd.count;
    U32 distance = RoundUnsigned((KEPT)sqrt(count) * 0.5f) + 1;

    if (gNeutralOrder.empty())
        FUN_10015a2c(map);
    if (gNeutralOrder.empty())
        return;
    U32 area = gNeutralOrder[gNeutral % gNeutralOrder.size()];
    gNeutral++;
    S32 last = map.areas[area].tileCount - 1;
    for (U32 i = 0; i < map.maxLoopCount; i++) {
        U32 index = map.randomIntegers.Generate(0, last);
        tile = map.areas[area].tiles[index];
        U32 x = FloorUnsigned(tile.GetX());
        U32 y = FloorUnsigned(tile.GetY());
        if (FUN_100147a7(map, herd, distance, x, y)) {
            FUN_10013c13(map, placed, herd, x, y, distance, area);
            return;
        }
    }
}

// Is there room for the herd around the tile?
bool FUN_100147a7(const RandomMap &map, const RandomMapHerd &herd, U32 distance, U32 x, U32 y)
{
    bool isPossible = true;

    for (U32 i = 0; i < map.areas.size() && isPossible; i++) {
        if (FloorUnsigned(map.areas[i].position.GetX()) == x && FloorUnsigned(map.areas[i].position.GetY()) == y)
            isPossible = false;
        else
            isPossible = true;
    }
    if (isPossible) {
        U32 toEdge = map.resourceToEdgeDistance > distance ? map.resourceToEdgeDistance : distance;
        U32 toWater = map.resourceToWaterDistance > distance ? map.resourceToWaterDistance : distance;
        isPossible = FUN_1001356e(map.valid, map.occupied, x, y, distance)
            && map.heights[x][y] <= map.maxResourceElevation && map.heights[x][y] >= map.landElevationThreshold
            && !FUN_10013628(map.valid, x, y, toEdge) && !FUN_100134b4(map.valid, map.land, x, y, toWater);
        if (isPossible)
            isPossible = distance * distance * 4 - FUN_10014307(map, x, y, distance) >= herd.count;
    }
    return isPossible;
}

void FUN_10014934(RandomMap &map, PlacedPoints &placed, const RandomMapHerd &herd, U32 area)
{
    float centerX = map.areas[area].position.GetX();
    float centerY = map.areas[area].position.GetY();
    U32 distance = RoundUnsigned((KEPT)sqrt(herd.count) * 0.5f) + 1;

    for (U32 i = 0; i < map.maxLoopCount; i++) {
        float angle = map.random.Generate() * 6.2831855f - 3.1415927f;
        float away = map.random.Generate() * (herd.maximumDistance - herd.minimumDistance) + herd.minimumDistance;
        float x = UMCos(angle) * away + centerX;
        float y = UMCos(1.5707964f - angle) * away + centerY;
        if (x >= 0.0f && y >= 0.0f) {
            U32 tileX = FloorUnsigned(x);
            U32 tileY = FloorUnsigned(y);
            if (FUN_100147a7(map, herd, distance, tileX, tileY)) {
                FUN_10013c13(map, placed, herd, tileX, tileY, distance, area);
                return;
            }
        }
    }
}

void FUN_10014aad(RandomMap &map, PlacedPoints &placed, S32 type)
{
    U32 count = map.areas.size();

    for (U32 i = 0; i < count; i++)
        if (!map.areas[i].isNeutral)
            FUN_10014b19(map, placed, type, i);
    FUN_10015299(map, placed, type);
}

// Draws a tile of the area up to maxLoopCount times. The first with the right
// distances is it, or else the one that came the nearest to them.
void FUN_10014b19(RandomMap &map, PlacedPoints &placed, S32 type, U32 area)
{
    GE2DPoint position = map.areas[area].position;
    GE2DPoint point;
    GE2DPoint best;
    float bestOff = 0.0f;
    S32 last = map.areas[area].tileCount - 1;
    U32 loops = map.maxLoopCount;

    if (map.areas[area].tileCount == 0)
        return;
#ifdef PORT
    if (type == kResourceFish && map.water.empty())
        return;                 // the original takes tile -1 and crashes
#endif
    for (U32 n = map.resourcePerPlayer[type]; n != 0; n--) {
        bool isPlaced = false;
        bool hasBest = false;
        for (U32 i = 0; i < loops && !isPlaced; i++) {
            U32 x;
            U32 y;
            bool isPossible;
            if (type == kResourceFish) {
                point = map.water[map.randomIntegers.Generate(0, map.water.size() - 1)];
                x = FloorUnsigned(point.GetX());
                y = FloorUnsigned(point.GetY());
                isPossible = FUN_100151f9(map, x, y);
            } else {
                point = map.areas[area].tiles[map.randomIntegers.Generate(0, last)];
                x = FloorUnsigned(point.GetX());
                y = FloorUnsigned(point.GetY());
                isPossible = FUN_100140e6(map, type, x, y);
            }
            if (!isPossible)
                continue;
            float distance = point.DistanceToSquared(position);
            if (FUN_1001506d(map, placed, type, x, y, area)) {
                FUN_10014e1a(map, placed, type, point, area);
                isPlaced = true;
            } else {
                const RandomMapDistances &limit = map.resourcePlacementLimit[type];
                KEPT off = Abs(distance - (distance < (KEPT)limit.minimum ? (KEPT)limit.minimum : (KEPT)limit.maximum));
                if (!hasBest) {
                    best = point;
                    hasBest = true;
                    bestOff = off;
                } else if (off < bestOff) {
                    best = point;
                    bestOff = off;
                }
            }
        }
        if (hasBest && !isPlaced)
            FUN_10014e1a(map, placed, type, best, area);
    }
}

void FUN_10014e1a(RandomMap &map, PlacedPoints &placed, S32 type, const GE2DPoint &point, U32 area)
{
    FUN_10014e36(map, placed, type, point, area);
}

void FUN_10014e36(RandomMap &map, PlacedPoints &placed, S32 type, const GE2DPoint &point, U32 area)
{
    GE2DPoint nearest;
    RandomMapResource resource;
    U32 x = FloorUnsigned(point.GetX() - 2.0f);
    U32 y = FloorUnsigned(point.GetY() - 2.0f);

    resource.type = type;
    resource.position = point;
#ifdef PORT
    if (type == kResourceTree && map.climates != 0)
        resource.kind = map.availableForests[map.GetClimate(FloorUnsigned(point.GetX()),
                                                               FloorUnsigned(point.GetY()))];
    else
#endif
    if (type == kResourceTree)
        resource.kind = map.availableForests[map.randomIntegers.Generate(0, map.availableForests.size() - 1)];
#ifdef PORT
    else
        resource.kind = 0;
#endif
    map.resources.push_back(resource);
    FUN_1001376f(map.occupied, x, y, 4);
    if (type != kResourceFish) {
        nearest = placed[area][0];
        for (U32 i = 0; i < placed[area].size(); i++) {
            if (point.DistanceToSquared(placed[area][i]) <= point.DistanceToSquared(nearest))
                nearest = placed[area][i];
        }
        FUN_100137d2(map.occupied, point, nearest, 0.75f);
        placed[area].push_back(point);
    }
}

bool FUN_1001506d(const RandomMap &map, const PlacedPoints &placed, S32 type, U32 x, U32 y, U32 area)
{
    GE2DPoint tile((KEPT)x, (KEPT)y);
    float minimum = (KEPT)map.resourcePlacementLimit[type].minimum;
    float maximum = (KEPT)map.resourcePlacementLimit[type].maximum;
    float separation = map.resourceSeperation * map.resourceSeperation;
    bool isPossible = true;

    for (U32 i = 0; i < placed.size() && isPossible; i++)
        for (U32 j = 0; j < placed[i].size() && isPossible; j++) {
            if (j == 0) {
                isPossible = tile != placed[i][0];
                if (isPossible && i == area && !map.areas[i].isNeutral) {
                    KEPT distance = tile.DistanceToSquared(placed[i][0]);
                    isPossible = distance >= minimum && distance <= maximum;
                }
            } else {
                isPossible = tile.DistanceToSquared(placed[i][j]) >= separation;
            }
        }
    return isPossible;
}

void FUN_10015299(RandomMap &map, PlacedPoints &placed, S32 type)
{
    if (gNeutralOrder.empty())
        FUN_10015a2c(map);
    if (gNeutralOrder.empty())
        return;
    for (U32 i = 0; i < map.resourcePerNeutralLand[type]; i++) {
        FUN_1001533d(map, placed, type, gNeutralOrder[gNeutral % gNeutralOrder.size()]);
        gNeutral++;
    }
}

void FUN_1001533d(RandomMap &map, PlacedPoints &placed, S32 type, U32 area)
{
    GE2DPoint point;
    GE2DPoint best;
    U32 loops = map.maxLoopCount;

#ifdef PORT
    if (map.areas[area].isMoon)
        return;
#endif
    for (U32 n = FUN_10015666(map, type, area); n != 0; n--) {
        bool isPlaced = false;
        bool hasBest = false;
        for (U32 i = 0; i < loops && !isPlaced; i++) {
            if (type != kResourceFish) {
                if (map.areas[area].tileCount == 0)
                    continue;
                point = map.areas[area].tiles[map.randomIntegers.Generate(0, map.areas[area].tileCount - 1)];
                U32 x = FloorUnsigned(point.GetX());
                U32 y = FloorUnsigned(point.GetY());
                if (!FUN_100140e6(map, type, x, y))
                    continue;
                if (FUN_1001506d(map, placed, type, x, y, area)) {
                    FUN_10014e1a(map, placed, type, point, area);
                    isPlaced = true;
                } else if (!hasBest) {
                    best = point;
                    hasBest = true;
                } else {
                    best = FUN_100155cc(map, area, best, point);
                }
            } else if (!map.water.empty()) {
                point = map.water[map.randomIntegers.Generate(0, map.water.size() - 1)];
                U32 x = FloorUnsigned(point.GetX());
                U32 y = FloorUnsigned(point.GetY());
                if (FUN_100151f9(map, x, y)) {
                    FUN_10014e1a(map, placed, kResourceFish, point, area);
                    isPlaced = true;
                }
            }
        }
        if (hasBest && !isPlaced)
            FUN_10014e1a(map, placed, type, best, area);
    }
}

const GE2DPoint &FUN_100155cc(const RandomMap &map, U32 area, const GE2DPoint &first, const GE2DPoint &second)
{
    static GE2DPoint result;
    GE2DPoint position = map.areas[area].position;

    if (position.DistanceToSquared(first) > position.DistanceToSquared(second))
        result = first;
    else
        result = second;
    return result;
}

U32 FUN_10015666(const RandomMap &map, S32 type, U32 area)
{
    if (map.areas[area].isNeutral)
        return 1;
    return map.resourcePerPlayer[type];
}

// As for the other resources, but at a drawn angle and distance from the
// player's position.
void FUN_1001568e(RandomMap &map, PlacedPoints &placed)
{
    GE2DPoint position;
    GE2DPoint point;
    GE2DPoint best;
    SPEND(10, placed.begin());
    U32 count = map.areas.size();

    for (U32 area = 0; area < count; area++) {
        if (!map.areas[area].isNeutral) {
            position = map.areas[area].position;
            float centerX = map.areas[area].position.GetX();
            float centerY = map.areas[area].position.GetY();
            for (U32 i = 0; i < map.ringResources.size(); i++) {
                const RandomMapRingResource &ring = map.ringResources[i];
                bool isPlaced = false;
                bool hasBest = false;
                float bestOff = 0.0f;
                for (U32 j = 0; j < map.maxLoopCount && !isPlaced; j++) {
                    float angle = map.random.Generate() * 6.2831855f - 3.1415927f;
                    float away = map.random.Generate() * (ring.maximum - ring.minimum) + ring.minimum;
                    float pointX = UMCos(angle) * away + centerX;
                    float pointY = UMCos(1.5707964f - angle) * away + centerY;
                    point.SetX(pointX);
                    point.SetY(pointY);
                    S32 x = Floor(pointX);
                    S32 y = Floor(pointY);
                    if (FUN_10002139(map.valid, x, y)
                        && ((map.ringResources[i].type != kResourceFish && FUN_100140e6(map, map.ringResources[i].type, x, y))
                            || (map.ringResources[i].type == kResourceFish && FUN_100151f9(map, x, y)))) {
                        float distance = point.DistanceToSquared(position);
                        if (FUN_1001506d(map, placed, map.ringResources[i].type, x, y, area)) {
                            FUN_10014e1a(map, placed, map.ringResources[i].type, point, area);
                            isPlaced = true;
                        } else {
                            // a squared distance, and one that isn't
                            KEPT off = distance - (map.ringResources[i].minimum > distance ? (KEPT)map.ringResources[i].minimum
                                                                                            : (KEPT)map.ringResources[i].maximum);
#ifdef PORT
                            if (IsFixed(kFixRingResourcesAreInTheirRing)) {
                                KEPT limit = map.ringResources[i].minimum;

                                off = distance - limit * limit;
                                if (distance > limit * limit) {
                                    limit = map.ringResources[i].maximum;
                                    off = distance - limit * limit;
                                }
                            }
#endif
                            off = Abs(off);
                            if (hasBest) {
                                if (off < bestOff) {
                                    bestOff = off;
                                    best = point;
                                }
                            } else {
                                bestOff = off;
                                best = point;
                                hasBest = true;
                            }
                        }
                    }
                }
                if (hasBest && !isPlaced)
                    FUN_10014e1a(map, placed, map.ringResources[i].type, best, area);
            }
        }
    }
}

void FUN_10015a2c(RandomMap &map)
{
    std::vector<S32> inner;
    std::vector<S32> outer;
    U32 count = map.areas.size();
    S32 i;
    U32 next;
    bool isOuterNext;

    gNeutralOrder.clear();
    for (i = 0; i < count; i++)
        if (map.areas[i].isNeutral && map.areas[i].tileCount != 0) {
            if (map.areas[i].isOuter)
                outer.push_back(i);
            else
                inner.push_back(i);
        }
    if (outer.empty() && inner.empty())
        return;
    if (!inner.empty()) {
        next = map.randomIntegers.Generate(0, inner.size() - 1);
        gNeutralOrder.push_back(inner[next]);
        isOuterNext = true;
        inner.erase(inner.begin() + next);
    } else {
        next = map.randomIntegers.Generate(0, outer.size() - 1);
        gNeutralOrder.push_back(outer[next]);
        isOuterNext = false;
        outer.erase(outer.begin() + next);
    }
    while (!outer.empty() || !inner.empty()) {
        float farthest = -1.0f;
        if (isOuterNext) {
            next = outer.size();
            for (i = 0; i < outer.size(); i++) {
                KEPT distance
                    = map.areas[gNeutralOrder.back()].position.DistanceToSquared(map.areas[outer[i]].position);
                if (distance > farthest) {
                    farthest = (float)distance - map.random.Generate() * (float)distance * 0.5f;
                    next = i;
                }
            }
            if (next < outer.size()) {
                gNeutralOrder.push_back(outer[next]);
                outer.erase(outer.begin() + next);
            }
            isOuterNext = false;
        } else {
            next = inner.size();
            for (i = 0; i < inner.size(); i++) {
                KEPT distance
                    = map.areas[gNeutralOrder.back()].position.DistanceToSquared(map.areas[inner[i]].position);
                if (distance > farthest) {
                    farthest = (float)distance - map.random.Generate() * (float)distance * 0.5f;
                    next = i;
                }
            }
            if (next < inner.size()) {
                gNeutralOrder.push_back(inner[next]);
                inner.erase(inner.begin() + next);
            }
            isOuterNext = true;
        }
    }
}
