// EETown: a town of a player. Its file's name isn't known.
#include "EETown.h"
#include "../common/Spend.h"
#include "../lle/UMath.h"
#include "EEAIContinentManager.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEPPatrolGroup.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "RTSTile.h"
#include "UnitClassRows.h"
#include "../common/Fixes.h"

const S32 kNearWater = 100;                     // squared, in tiles

EETown::EETown(EEPlayer *player, S32 number)
{
    mPlayer = player;
    mNumber = number;
    mType = kAreaTown;
    mArea = 0;
    mPatrolGroup = NULL;
    mIsNearWater = false;
#ifdef PORT
    mIsNearSpace = false;
#endif
    FUN_004a6b7f();
}

EETown::~EETown()
{
    FUN_004a6b7f();
}

bool EETown::FUN_004a6817(EEUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;
    U2DPoint<S32> tile;
    EEUnitClass *unitClass = unit->mClass;
    EETechTreeNode *technology = unit->FUN_0040dce7();
    U32 worth = unitClass->mField_370;
    S32 count = 1;
    bool result = false;

    if (mTiles.Size() != 0 || FUN_004a7295(unit)) {
        tile = unit->FUN_00616a49(true, 1);
        result = true;
        FUN_004a69e3(tile);
        if (!EEWorld::DAT_00918300.mUnknownb98) {
            if (mPatrolGroup == NULL && mHull.GetPointCount() > 1) {
                FUN_004a6cb4();
                if (mPatrolGroup == NULL) {
                    mPatrolGroup = new EEPPatrolGroup;
                    mPatrolGroup->mUnknown1d = true;
                    mPlayer->FUN_005545c9(mPatrolGroup);
                }
            }
            if (mPatrolGroup != NULL) {
                for (U32 i = 0; i < mHull.GetPointCount(); i++)
                    tiles.push_back(mHull.GetPoint(i));
                mPatrolGroup->FUN_00552c98(tiles, mPlayer->mPlayerNumber);
            }
        }
        if (unitClass->mIsInSet9) {
            mUnknown7c++;
            count = 0;
            worth = worth * 0.1f;
        }
        switch (unitClass->mIndex) {
        case kDock:
        case kNavalYard:
            mUnknown88++;
            break;
        case kAirport:
            mUnknown8c++;
            break;
        }
        if (technology != NULL && technology->mData->mKind == kTechWonder) {
            mUnknown84++;
            count--;
        }
        mUnknown90++;
        if (count > 0)
            mUnknown80++;
        mUnknown78 += worth;
    }
    SPEND(4, mTiles.Size());
    return result;
}
bool EETown::FUN_004a69e3(const U2DPoint<S32> &tile)
{
    std::vector<U2DPoint<S32> > tiles;
    bool isCorner = false;

    if (mArea == 0)
        mArea = DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY());
    if (mHull.FUN_0040dda4(tile)) {
        U32 i = 0;
        if (i < mHull.GetPointCount())
            do {
                const U2DPoint<S32> &corner = mHull.GetPoint(i);
                if (corner.GetX() == tile.GetX() && corner.GetY() == tile.GetY()) {
                    isCorner = true;
                    break;
                }
                i++;
            } while (i < mHull.GetPointCount());
        mTiles.Insert(tile);
        if (isCorner) {
            mTiles.BuildPointList(tiles, 1);
            FUN_00411242(tiles);
            if (!EEWorld::DAT_00918300.mUnknownb98)
                FUN_004a6bca();
        }
    } else {
        mTiles.Insert(tile);
        mTiles.BuildPointList(tiles, 1);
        FUN_00411242(tiles);
        if (!EEWorld::DAT_00918300.mUnknownb98)
            FUN_004a6bca();
    }
    SPEND(6, mTiles.Size());
    return true;
}
void EETown::FUN_004a6ace(EETown *other)
{
    std::vector<U2DPoint<S32> > tiles;

    other->mTiles.BuildPointList(tiles, 1);
    mUnknown8c += other->mUnknown8c;
    mUnknown90 += other->mUnknown90;
    mUnknown80 += other->mUnknown80;
    mUnknown88 += other->mUnknown88;
    mUnknown78 += other->mUnknown78;
    mUnknown7c += other->mUnknown7c;
    mUnknown84 += other->mUnknown84;
    for (S32 i = tiles.size() - 1; i >= 0; i--)
        mTiles.Insert(tiles[i]);
}

void EETown::FUN_004a6b7f()
{
    mUnknown8c = 0;
    mUnknown90 = 0;
    mUnknown80 = 0;
    mUnknown88 = 0;
    mUnknown78 = 0;
    mUnknown7c = 0;
    mUnknown84 = 0;
    mArea = 0;
    mReach = 256;
    if (mPatrolGroup != NULL) {
        mPatrolGroup->Dereference();
        mPatrolGroup = NULL;
    }
}

bool EETown::FUN_004a6bca()
{
    std::vector<U16> continents;
    U2DPoint<S32> its;
    U2DPoint<S32> water;

    mIsNearWater = false;
#ifdef PORT
    mIsNearSpace = false;
#endif
    if (mArea != 0 && mTiles.Size() > 0) {
        DAT_00917bc8.FUN_00425541(continents, mArea);
        for (S32 i = continents.size() - 1; i >= 0 && !mIsNearWater; i--) {
            EEAIContinent *continent = DAT_00917bc8.GetContinent(continents[i]);
            if (continent != NULL && continent->mKind == 2 && continent->FUN_0041143b(this, its, water))
                mIsNearWater = its.DistanceToSquared(water) <= kNearWater;
        }
    }
#ifdef PORT
    for (U16 number : continents) {
        EEAIContinent *continent = DAT_00917bc8.GetContinent(number);

        if (mTiles.Size() > 0 && !mIsNearSpace && continent != NULL && continent->mKind == kContinentSpace
            && continent->FUN_0041143b(this, its, water))
            mIsNearSpace = its.DistanceToSquared(water) <= kNearWater;
    }
#endif
    SPEND(2, continents.size());
    return mIsNearWater;
}

void EETown::FUN_004a6cb4()
{
    for (U32 i = 0; i < mHull.GetPointCount() && mPatrolGroup == NULL; i++) {
        RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(mHull.GetPoint(i).GetX(), mHull.GetPoint(i).GetY());
        if (tile != NULL)
            for (RTSTUnitList *there = tile->mFirstUnit; there != NULL && mPatrolGroup == NULL; there = there->mNext) {
                EEUnit *unit = (EEUnit *)there->mUnit;
                if (unit != NULL && unit->mClass->mIndex == kPathPoint && unit->mPlayer == mPlayer) {
                    EEPPatrolGroup *group = unit->mComplexUnit->GetPatrolGroup();
                    if (group != NULL) {
                        mPatrolGroup = group;
                        group->Reference();
                    }
                }
            }
    }
    SPEND(6, mTiles.Size());
}
U2DPoint<S32> EETown::FUN_004115b4()
{
    U2DPoint<S32> tile;
    bool isIn = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    if (map != NULL)
        for (S32 i = 15; i >= 0 && !isIn; i--) {
            S32 x = gPhysicsThread->FUN_005531c2(0, mHull.GetBounds().GetWidth());
            tile.SetX(mHull.GetBounds().GetLeft() + x);
            S32 y = gPhysicsThread->FUN_005531c2(0, mHull.GetBounds().GetHeight());
            tile.SetY(mHull.GetBounds().GetTop() + y);
            if (map->FUN_0040dd00(tile) != NULL)
                isIn = mHull.FUN_0040dda4(tile);
        }
    if (!isIn)
        tile = EEAIArea::FUN_004115b4();
    return tile;
}

bool EETown::FUN_004a6e54(EEUnit *unit)
{
    EEUnitClass *unitClass = unit->mClass;
    U2DPoint<S32> tile;
    bool result = unit->mTile != NULL && unitClass->mFamily != 35;

    if (result)
        result = unitClass->Slot54() || unitClass->mClassType == 19;
    if (result)
        result = unitClass->mSpeed == 0.0f && (!unitClass->mIsInSet9 || unit->GetPlayer()->mHumanPlayer != NULL);
    if (result) {
        tile = unit->FUN_00616a49(true, 1);
        result = false;
        if (DAT_00917bc8.IsOnMap(tile.GetX(), tile.GetY())) {
            EEAIContinent *continent = DAT_00917bc8.FUN_0041c537(tile.GetX(), tile.GetY());
            if (continent != NULL)
                result = continent->mKind == 1;
        }
    }
    return result;
}

// the original stores the old number again
#ifdef PORT
#define LESS_ONE(count) (IsFixed(kFixTownsCountWhatTheyLose) ? (count) - 1 : (count))
#else
#define LESS_ONE(count) (count)--
#endif

bool EETown::FUN_004a6eef(EEUnit *unit)
{
    U2DPoint<S32> tile;
    EEUnitClass *unitClass = unit->mClass;
    EETechTreeNode *technology = unit->FUN_0040dce7();
    U32 worth = unitClass->mField_370;
    S32 count = 1;
    bool result = true;

    if (FUN_004a7295(unit)) {
        tile = unit->FUN_00616a49(true, 1);
        result = FUN_004a7111(tile);
        if (unitClass->mIsInSet9) {
            mUnknown7c = mUnknown7c > 0 ? LESS_ONE(mUnknown7c) : 0;
            count = 0;
            worth = worth * 0.1f;
        }
        switch (unitClass->mIndex) {
        case kDock:
        case kNavalYard:
            mUnknown88 = mUnknown88 > 0 ? LESS_ONE(mUnknown88) : 0;
            break;
        case kAirport:
            mUnknown8c = mUnknown8c > 0 ? LESS_ONE(mUnknown8c) : 0;
            break;
        }
        if (technology != NULL && technology->mData->mKind == kTechWonder) {
            mUnknown84 = mUnknown84 > 0 ? LESS_ONE(mUnknown84) : 0;
            count--;
        }
        mUnknown90 = mUnknown90 > 0 ? LESS_ONE(mUnknown90) : 0;
        if (count > 0)
            mUnknown80 = mUnknown80 > 0 ? LESS_ONE(mUnknown80) : 0;
        if (mUnknown78 > worth)
            mUnknown78 -= worth;
        else
            mUnknown78 = 0;
    }
    return result;
}

void EETown::FUN_004a7054()
{
    std::vector<U2DPoint<S32> > tiles;

    if (mPatrolGroup == NULL && mHull.GetPointCount() > 1) {
        FUN_004a6cb4();
        if (mPatrolGroup == NULL) {
            mPatrolGroup = new EEPPatrolGroup;
            mPatrolGroup->mUnknown1d = true;
            mPlayer->FUN_005545c9(mPatrolGroup);
        }
    }
    if (mPatrolGroup != NULL) {
        for (S32 i = 0; i < (S32)mHull.GetPointCount(); i++)
            tiles.push_back(mHull.GetPoints()[i]);
        mPatrolGroup->FUN_00552c98(tiles, mPlayer->mPlayerNumber);
    }
}

bool EETown::FUN_004a7111(const U2DPoint<S32> &tile)
{
    std::vector<U2DPoint<S32> > corners;
    std::vector<U2DPoint<S32> > tiles;
    bool isCorner = false;
    bool result = false;
    U32 i;

    i = 0;
    if (i < mHull.GetPointCount())
        do {
            const U2DPoint<S32> &corner = mHull.GetPoint(i);
            if (corner.GetX() == tile.GetX() && corner.GetY() == tile.GetY()) {
                isCorner = true;
                break;
            }
            i++;
        } while (i < mHull.GetPointCount());
    if (mTiles.Contains(tile)) {
        result = true;
        mTiles.Remove(tile);
    }
    if (isCorner) {
        mTiles.BuildPointList(tiles, 1);
        if (tiles.size() > 0) {
            mHull.SetPoints(tiles, false);
            if (!EEWorld::DAT_00918300.mUnknownb98 && !EEWorld::DAT_00918300.mUnknownb99)
                FUN_004a6bca();
            SPEND(1, mHull.GetPointCount());
        } else {
            mHull.Clear();
        }
        if (!EEWorld::DAT_00918300.mUnknownb98) {
            if (mPatrolGroup == NULL)
                FUN_004a6cb4();
            if (mPatrolGroup != NULL) {
                for (i = 0; i < mHull.GetPointCount(); i++)
                    corners.push_back(mHull.GetPoint(i));
                mPatrolGroup->FUN_00552c98(corners, mPlayer->mPlayerNumber);
            }
        }
    }
    SPEND(2, mTiles.Size());
    return result;
}
bool EETown::FUN_004a7295(EEUnit *unit)
{
    U2DPoint<S32> tile;
    U2DPoint<S32> its;
    bool result = false;

    if (unit->mPlayer == mPlayer && FUN_004a6e54(unit)) {
        result = mTiles.Size() == 0;
        if (!result) {
            tile = unit->FUN_00616a49(true, 1);
            U16 area = DAT_00917bc8.FUN_00412f4c(tile.GetX(), tile.GetY());
            result = false;
            if (area == mArea || mArea == 0) {
                result = mHull.FUN_0040dda4(tile);
                if (!result) {
                    its = FUN_004113e2(tile);
                    result = its.DistanceToSquared(tile) <= mReach;
                }
            }
        }
    }
    return result;
}
