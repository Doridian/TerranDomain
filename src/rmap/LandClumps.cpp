#include "LandClumps.h"

#include "Rounding.h"
#include "Tiles.h"

EELandClumps::EELandClumps(RandomMap &map, BoolGrid &taken, std::vector<S32> &radii, U32 count, float chaos,
                           U32 tiles, U32 tilesPerClump, S32 area, bool isNeutral)
    : EEClumps(map, taken, chaos, count, tiles, tilesPerClump, radii), mLand(&map.land), mArea(area)
{
    mNumber = map.areas[area].number;
    mIsNeutral = isNeutral;
    mWaterBorder = map.waterBorder;
    map.flatClumps[area].resize(count);
    mTeam = map.areas[area].team;
}

EELandClumps::~EELandClumps()
{
}

bool EELandClumps::StartClump(const GE2DPoint &center)
{
    RandomMap *map = mMap;
    bool isStarted = EEClumps::StartClump(center);

    if (isStarted && mCurrent == 0 && !mIsNeutral) {
        S32 fromX = Floor(center.GetX() + map->start.GetLeft());
        S32 fromY = Floor(center.GetY() + map->start.GetBottom());
        S32 toX = Floor(center.GetX() + map->start.GetRight()) + 1;
        S32 toY = Floor(center.GetY() + map->start.GetTop()) + 1;
        for (S32 x = fromX; x <= toX; x++)
            for (S32 y = fromY; y <= toY; y++)
                if (FUN_10002139(map->valid, x, y) && IsFree(x, y))
                    AddTile(x, y, true);
    }
    RandomMapClump &clump = mMap->flatClumps[mArea][mCurrent];
    clump.center = center;
    clump.radius = 0.0f;
    return isStarted;
}

bool EELandClumps::IsAvailable(S32 x, S32 y)
{
    bool isAvailable = FUN_10007a8d(x, y);

#ifdef PORT
    if (isAvailable && mMap->areas[mArea].isMoon)
        return GE2DPoint(x, y).DistanceTo(mMap->flatClumps[mArea][mCurrent].center) <= mMap->moonSize * 0.8f;
    if (isAvailable && !mMap->planets.empty()) {
        const RandomMapPlanet &planet = mMap->planets[mMap->areas[mArea].planet];
        return GE2DPoint(x, y).DistanceTo(planet.center) <= planet.radius - mMap->random.Generate(0.0f, 1.0f) * mWaterBorder;
    }
    if (isAvailable && mWaterBorder > 0 && mMap->IsOnePlanet())
        return GE2DPoint(x, y).DistanceTo(mMap->moonRing.center) <= mMap->GetPlanetRadius();
#endif
    if (isAvailable && mWaterBorder > 0)
    {
        S32 border = URound(mMap->random.Generate(0.75f, 1.0f) * mWaterBorder);
        BoolGrid &valid = *mValid;
        isAvailable = !FUN_10013628(valid, x, y, border);
    }
    return isAvailable;
}

bool EELandClumps::IsTaken(U32 x, U32 y)
{
    return FUN_10007b0d(x, y) && (*mLand)[x][y] != 0;
}

bool EELandClumps::IsFree(U32 x, U32 y)
{
    return FUN_10007b0d(x, y) && (*mLand)[x][y] == 0;
}

void EELandClumps::AddTile(S32 x, S32 y, bool)
{
    GE2DPoint tile(x, y);

    EEClumps::AddTile(x, y, false);
    (*mLand)[x][y] = mIsNeutral ? mNumber + kNeutralOwner : mNumber + 1;
#ifdef PORT
    if (mMap->areas[mArea].isMoon)
        (*mLand)[x][y] |= kMoonOwner;
#endif
    mMap->flatClumps[mArea][mCurrent].FUN_100092e6(tile);
}

void RandomMapClump::FUN_100092e6(const GE2DPoint &point)
{
    KEPT distance = point.DistanceToSquared(center);

    if (distance > radius * radius)
        radius = UMFastMath::Sqrt(distance);
}

void EELandClumps::AddClump()
{
    RandomMapClump clump;

    EEClumps::AddClump();
    mMap->flatClumps[mArea].push_back(clump);
}
