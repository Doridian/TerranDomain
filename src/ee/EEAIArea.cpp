#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEAIArea.h"

#include "EEInfluenceTable.h"
#include "EEPhysics.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitsInArea.h"
#include "../common/Spend.h"


// (our names)
struct IsOnTiles {
    IsOnTiles(EEAIArea *area) : mArea(area) {}
    bool operator()(EEComplexUnit *unit) const
    {
        return mArea->FUN_0040dd2e(unit->GetTilePoint());
    }

    EEAIArea *mArea;
};

struct IsInHull {
    IsInHull(EEAIArea *area) : mArea(area) {}
    bool operator()(EEComplexUnit *unit) const
    {
        return mArea->GetIsInHull(unit->GetTilePoint());
    }

    EEAIArea *mArea;
};

bool EEAIArea::FUN_0040dd2e(const U2DPoint<S32> &tile)
{
    bool result = mHull.FUN_0040dda4(tile);
    if (result)
        result = mTiles.Contains(tile);
    return result;
}

EEAIArea::EEAIArea()
{
    mID = 0;
    mType = 0;
}

EEAIArea::~EEAIArea()
{
}

void EEAIArea::FUN_00411220(const std::vector<U2DPoint<S32> > &tiles, bool isUpdated)
{
    mTiles.Insert(tiles);
    if (isUpdated)
        FUN_0041166f();
}

void EEAIArea::FUN_00411242(const std::vector<U2DPoint<S32> > &tiles)
{
    std::vector<U2DPoint<S32> > corners;
    mTiles.Create(tiles);
    mTiles.GetOnlyExtremeEdgePoints(corners);
    mHull.SetPoints(corners, false);
    FUN_004112a0(EEWorld::DAT_00918300.mInfluence);
}

void EEAIArea::FUN_004112a0(EEInfluenceTable *table)
{
    SPEND(2, kNoItems.size());
    if (table != NULL) {
        mRegions.SetTopLeft(table->GetRegion(mHull.GetBounds().GetTopLeft().GetX(), mHull.GetBounds().GetTopLeft().GetY()));
        mRegions.SetBottomRight(table->GetRegion(mHull.GetBounds().GetBottomRight().GetX(), mHull.GetBounds().GetBottomRight().GetY()));
    }
}

float EEAIArea::FUN_0041135b(EEAIArea *other)
{
    U2DPoint<S32> point;
    U2DPoint<S32> othersPoint;
    mHull.GetClosestPoints(other->mHull, point, othersPoint);
    return point.FUN_0041210d(othersPoint);
}

void EEAIArea::FUN_00411396(std::vector<EEComplexUnit *> &units)
{
    if (mTiles.Size() > 0)
        FUN_00488b73(mHull.GetBounds(), units, IsOnTiles(this), true);
}

void EEAIArea::FUN_004113bc(std::vector<EEComplexUnit *> &units)
{
    if (mTiles.Size() > 0)
        FUN_00488b73(mHull.GetBounds(), units, IsInHull(this), true);
}

U2DPoint<S32> EEAIArea::FUN_004113e2(const U2DPoint<S32> &tile)
{
    U2DPoint<S32> result;
    if (!mHull.FUN_0040dda4(tile))
        result = mHull.GetClosestPoint(tile);
    else
        result = tile;
    return result;
}

U2DPoint<S32> EEAIArea::FUN_00411423(const U2DPoint<S32> &tile)
{
    return mTiles.GetClosestPoint(tile);
}

bool EEAIArea::FUN_0041143b(EEAIArea *other, U2DPoint<S32> &tile, U2DPoint<S32> &othersTile)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > unused;
    U2DPoint<S32> closest;
    bool result = mTiles.Size() != 0 && other->mTiles.Size() != 0;
    tile.SetXY(0, 0);
    othersTile.SetXY(0, 0);
    other->mHull.FUN_00412187();
    if (result) {
        mTiles.BuildPointList(tiles, 1);
        tile = tiles.back();
        othersTile = other->mHull.GetClosestPoint(tile);
        S32 least = tile.DistanceToSquared(othersTile);
        for (S32 i = tiles.size() - 2; i >= 0; i--) {
            closest = other->mHull.GetClosestPoint(tiles[i]);
            S32 distance = closest.DistanceToSquared(tiles[i]);
            if (distance < least) {
                least = distance;
                tile = tiles[i];
                othersTile = closest;
            }
        }
    }
    return result;
}

U2DPoint<S32> EEAIArea::FUN_004115b4()
{
    U2DPoint<S32> tile;
    if (mTiles.Size() > 0)
        tile = mTiles.GetRandomPoint(gPhysicsThread->mRandom);
    return tile;
}

void EEAIArea::FUN_004115eb(std::vector<U2DPoint<S32> > &tiles)
{
    U2DConvexHull<S32>::Rows rows;
    U2DConvexHull<S32>::Rows::iterator row;
    mHull.GetTileRows(rows);
    for (row = rows.begin(); row != rows.end(); ++row) {
        S32 y = (*row).first;
        for (S32 x = (*row).second.first; x <= (*row).second.second; x++)
            tiles.push_back(U2DPoint<S32>(x, y));
    }
}

void EEAIArea::FUN_0041166f()
{
    std::vector<U2DPoint<S32> > corners;
    mTiles.GetOnlyExtremeEdgePoints(corners);
    mHull.SetPoints(corners, false);
    FUN_004112a0(EEWorld::DAT_00918300.mInfluence);
}

bool EEAIArea::FUN_004116bc(const U2DPoint<S32> &tile)
{
    std::vector<U2DPoint<S32> > corners;
    bool result = false;
    if (mTiles.Remove(tile)) {
        result = true;
        mTiles.GetOnlyExtremeEdgePoints(corners);
        mHull.SetPoints(corners, false);
    }
    return result;
}

#ifndef PORT
// Asks for the copy that the original calls where ours has it inline. Nothing uses the pointer.
bool (IsInHull::*gIsInHull)(EEComplexUnit *) const = &IsInHull::operator();
#endif
