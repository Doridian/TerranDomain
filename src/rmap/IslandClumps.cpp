#include "IslandClumps.h"

EEIslandClumps::EEIslandClumps(RandomMap &map, BoolGrid &taken, std::vector<S32> &radii, U32 count, float chaos,
                               U32 tiles, U32 tilesPerClump, S32 area, bool isNeutral, bool isWithTeams)
    : EELandClumps(map, taken, radii, count, chaos, tiles, tilesPerClump, area, isNeutral)
{
    mRiverWidth = map.riverWidth;
    mIsWithTeams = isWithTeams;
}

EEIslandClumps::~EEIslandClumps()
{
}

bool EEIslandClumps::IsAvailable(S32 x, S32 y)
{
    return EELandClumps::IsAvailable(x, y) && !FUN_10008bb2(x, y);
}

bool EEIslandClumps::FUN_10008bb2(U32 x, U32 y)
{
    GE2DPoint tile;



    tile.SetX((float)x);
    tile.SetY((float)y);
    U32 least = 1;
    if (mRiverWidth > 1)
        least = mRiverWidth * 3 / 4;
    float width = (float)mMap->randomIntegers.Generate(least, mRiverWidth);
    bool isTooNear = false;
    if (!mMap->teamGrowth) {
        U32 count = mMap->areas.size();
        for (U32 i = 0; i < count; i++)
            if (i != mArea)
                for (U32 j = 0; j < mMap->flatClumps[i].size() && !isTooNear; j++) {
                    float distance = width + mMap->flatClumps[i][j].radius;
                    isTooNear = tile.DistanceToSquared(mMap->flatClumps[i][j].center) <= distance * distance;
                }
    } else {
        U32 count = mMap->areas.size();
        for (U32 i = 0; i < count; i++)
            if (mMap->areas[i].team != mMap->areas[mArea].team)
                for (U32 j = 0; j < mMap->flatClumps[i].size() && !isTooNear; j++) {
                    float distance = width + mMap->flatClumps[i][j].radius;
                    isTooNear = tile.DistanceToSquared(mMap->flatClumps[i][j].center) <= distance * distance;
                }
    }
    return isTooNear;
}
