#include "TreeClumps.h"

#include "Resources.h"
#include "Tiles.h"

EETreeClumps::EETreeClumps(RandomMap &map, BoolGrid &taken, float chaos, U32 count, U32 tiles, U32 tilesPerClump,
                           std::vector<S32> &radii, S32 owner, bool isNeutral)
    : EEClumps(map, taken, chaos, count, tiles, tilesPerClump, radii), mLand(&map.land), mFlat(&map.flat),
      mResources(&map.resources), mHeights(&map.heights)
{
    U32 areas = map.areas.size();

    mOwner = owner;
    mToEdgeDistance = map.resourceToEdgeDistance;
    mToWaterDistance = map.resourceToWaterDistance;
    mLandElevationThreshold = map.landElevationThreshold;
    mIsNeutral = isNeutral;
    mFreeRadiusSquared = map.forestFreeRadius * map.forestFreeRadius;
    for (U32 i = 0; i < areas; i++)
        if (!map.areas[i].isNeutral)
            mPlayers.push_back(map.areas[i].position);
#ifdef PORT
    if (map.climates != 0)
        mForest = 0;                    // the climate says it, tile by tile
    else
#endif
    mForest = map.availableForests[map.randomIntegers.Generate(0, map.availableForests.size() - 1)];
}

EETreeClumps::~EETreeClumps()
{
}

bool EETreeClumps::IsAvailable(S32 x, S32 y)
{
    const BoolGrid &valid = *mValid;
    GE2DPoint tile(x, y);

    if (FUN_10002139(valid, x, y) && FUN_10009b9d(tile)) {
        const RandomMap &map = *mMap;

        if (FUN_100140e6(map, kResourceTree, x, y))
            return true;
    }
    return false;
}

bool EETreeClumps::FUN_10009b9d(const GE2DPoint &tile)
{
    U32 count = mPlayers.size();
    bool isFar = true;

    for (U32 i = 0; i < count && isFar; i++)
        isFar = tile.DistanceToSquared(mPlayers[i]) >= mFreeRadiusSquared;
    return isFar;
}

void EETreeClumps::AddTile(S32 x, S32 y, bool take)
{
    RandomMapResource tree;

    tree.position.SetX(x);
    tree.position.SetY(y);
    tree.type = kResourceTree;
    tree.kind = mForest;
#ifdef PORT
    if (mMap->climates != 0)
        tree.kind = mMap->availableForests[mMap->GetClimate((*mLand)[x][y])];
#endif
    mResources->push_back(tree);
    EEClumps::AddTile(x, y, take);
}
