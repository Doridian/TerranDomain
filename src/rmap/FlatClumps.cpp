#include "FlatClumps.h"

#include "Rounding.h"
#include "Tiles.h"

EEFlatClumps::EEFlatClumps(RandomMap &map, std::vector<S32> &radii, U32 count, float chaos, U32 tiles,
                           U32 tilesPerClump, S32 owner, bool isNeutral)
    : EEClumps(map, map.flat, chaos, count, tiles, tilesPerClump, radii), mAreas(&map.areas), mOwner(owner),
      mIsNeutral(isNeutral)
{
}

EEFlatClumps::~EEFlatClumps()
{
}

bool EEFlatClumps::StartClump(const GE2DPoint &center)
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
    return isStarted;
}

bool EEFlatClumps::IsAvailable(S32 x, S32 y)
{
    OwnerGrid *land;

    return FUN_10007a8d(x, y) && (land = &mMap->land, FUN_1001372f(*land, x, y, mOwner, mIsNeutral));
}
