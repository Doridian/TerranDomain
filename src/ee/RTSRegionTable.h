// RTSRegionTable: the map in squares of so many tiles, and for each what is in
// it. Its name is from RTTI, its members' are ours.
#ifndef EE_RTSREGIONTABLE_H
#define EE_RTSREGIONTABLE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/U2DPoint.h"
#include "../lle/U2DRectangle.h"
#include "../lle/UMath.h"
#include "RTSMap.h"

#include <algorithm>
#include <vector>

// What is in a region. The name is ours; in the original these two are calls of
// functions that are the same as a vector's, where the vector's own are inline.
template <class T>
class RTSRegion {
public:
    S32 FUN_004a670a() const;                   // how many
    T &FUN_00492969(S32 index);
    void FUN_00625c84(const T &unit)            // takes one out
    {
        std::vector<T>::iterator found = std::find(mUnits.begin(), mUnits.end(), unit);
        if (found != mUnits.end())
            mUnits.erase(found);
    }

    std::vector<T> mUnits;
};

class EEComplexUnit;

template <>
S32 RTSRegion<EEComplexUnit *>::FUN_004a670a() const;

template <>
EEComplexUnit *&RTSRegion<EEComplexUnit *>::FUN_00492969(S32 index);

template <class T>
class RTSRegionTable {
public:
    RTSRegionTable(RTSMap *map, S32 tilesPerRegion)
    {
        U32 width = UMCeilUnsigned((float)map->mSize / tilesPerRegion);
        mWidth = width;
        mHeight = width;
        mTilesPerRegion = tilesPerRegion;
        mTilesInRegion = tilesPerRegion * tilesPerRegion;
        mRegions = new RTSRegion<T>[mWidth * mHeight];
    }
    virtual ~RTSRegionTable() { delete[] mRegions; }

    U2DPoint<S32> GetRegion(S32 x, S32 y) const { return U2DPoint<S32>(x / mTilesPerRegion, y / mTilesPerRegion); }
    RTSRegion<T> *FUN_00414c3e(const U2DPoint<S32> &region)   // what is in one, NULL outside
    {
        U32 x = region.GetX();
        if (x < mWidth) {
            U32 y = region.GetY();
            if (y < mHeight)
                return &mRegions[x * mHeight + y];
        }
        return NULL;
    }

    // the regions that a rectangle of tiles touches
    U2DRectangle<S32> FUN_00411b87(const U2DRectangle<S32> &tiles) const
    {
        U2DRectangle<S32> regions;

        regions.SetLeft(tiles.GetLeft() / mTilesPerRegion);
        regions.SetBottom(tiles.GetBottom() / mTilesPerRegion);
        regions.SetRight(tiles.GetRight() / mTilesPerRegion);
        regions.SetTop(tiles.GetTop() / mTilesPerRegion);
        return regions;
    }

    // what is in a region, NULL outside (our name)
    RTSRegion<T> *GetUnits(U32 x, U32 y) const
    {
        return x < mWidth && y < mHeight ? &mRegions[mHeight * x + y] : NULL;
    }
    RTSRegion<T> *FUN_00414c3e(const U2DPoint<S32> &region) const { return GetUnits(region.GetX(), region.GetY()); }

    RTSRegion<T> *mRegions;                     // 4
    S32 mTilesPerRegion;                        // 8  both ways
    U32 mTilesInRegion;                         // c
    U32 mWidth;                                 // 10 in regions
    U32 mHeight;                                // 14
};

#endif
