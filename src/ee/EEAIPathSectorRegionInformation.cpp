#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEAIPathSectorRegionInformation.h"

#include "../lle/UMath.h"
#include "RTSMap.h"

EEAIPathSectorRegionInformation::EEAIPathSectorRegionInformation()
{
    FUN_0042e476();
}

U2DPoint<S32> EEAIPathSectorRegionInformation::FUN_0042c294(const U2DPoint<S32> &place)
{
    return U2DPoint<S32>((place.GetX() + 1) * mSize - 1, (place.GetY() + 1) * mSize - 1);
}

void EEAIPathSectorRegionInformation::FUN_0042e476()
{
    mCountX = 0;
    mCountY = 0;
    mSize = 0;
    mTileCount = 0;
}

void EEAIPathSectorRegionInformation::FUN_0042e485(RTSMap *map, S32 size)
{
    S32 count = UMCeil((float)map->GetSize() / size);
    mCountX = count;
    mCountY = count;
    mSize = size;
    mTileCount = size * size;
}
