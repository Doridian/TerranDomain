#define U2DPOINT_INLINE
#include "EECPIArmy.h"

#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"
#include "EEWorld.h"

const U32 kAreaArmy = 6;                // its EEAIArea::mType (our name)

EECPIArmy::EECPIArmy()
{
    mUnknown68 = 0;
    mUnknown6c = 0;
    mPower = 0;
    mContinent = 0;
    mUnknown7c = 0;
    mUnknown84 = false;
    mUnknown74 = 0;
    mType = kAreaArmy;
    mReach = 144;
}

void EECPIArmy::FUN_0047bdf0(EEComplexUnit *unit)
{
    U2DPoint<S32> tile;
    EEComplexUnit *at = unit->mUnknown1d8 != NULL ? unit->mUnknown1d8 : unit;

    if (at != NULL && unit->mTileX != kOffTheMap) {
        tile.SetXY(at->mTileX, at->mTileY);
        if (mTiles.Size() > 0) {
            mRegions.Extend(tile);
        } else {
            mRegions.SetTopLeft(tile);
            mRegions.SetBottomRight(tile);
        }
        mTiles.Insert(U2DPoint<S32>(at->mTileX, at->mTileY));
        mPower += at->mClass->mField_370;
    }
}

void EECPIArmy::FUN_0047be74(EECPIArmy *other)
{
    std::vector<U2DPoint<S32> > tiles;

    other->mTiles.BuildPointList(tiles, true);
    for (S32 i = tiles.size() - 1; i >= 0; i--)
        mTiles.Insert(tiles[i]);
    mPower += other->mPower;
    mUnknown7c += other->mUnknown7c;
}

bool EECPIArmy::FUN_0047bee9(EEComplexUnit *unit)
{
    U2DPoint<S32> tile;
    U2DPoint<S32> nearest;

    if (unit->mUnknown1d8 != NULL)
        unit = unit->mUnknown1d8;

    bool result = (unit->mClass->mTerrain & kUnitOnLand) != 0;

    if (result) {
        U16 continent = DAT_00917bc8.FUN_0041e111(unit);

        if (continent == mContinent || mContinent == 0) {
            if (mTiles.Size() > 0) {
                tile.SetXY(unit->mTileX, unit->mTileY);
                result = mRegions.FUN_0040ddc6(tile);
                if (!result) {
                    nearest = mRegions.FUN_005dfafc(tile);
                    result = nearest.DistanceToSquared(tile) <= mReach;
                }
            } else {
                result = true;
            }
        } else {
            result = false;
        }
    }
    return result;
}
