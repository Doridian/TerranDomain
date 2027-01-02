#include "EEUGExplore.h"

#include "../lle/FSFile.h"
#include "../lle/UFloat.h"
#include "../lle/UWideString.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#include "EEAIPathArea.h"
#include "EEAIPathSubSector.h"
#include "EEActiveGroup.h"
#include "EEAutoPathRequest.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPathManager.h"
#include "EEPhysics.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "Passable.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

#include <math.h>
#ifdef PORT
#include "../common/Edition.h"
#endif

const UString EEUGExplore::sDataStringID("EEUGExplore-Data");

EEUGExplore::EEUGExplore(bool unknown1c) : EEUnitGoal(kGoalExplore, unknown1c)
{
    mNoUnexploredAreas = false;
    mNoNonVisibleAreas = false;
    mSearchRadius = 0;
}

EEUGExplore::~EEUGExplore()
{
}

void EEUGExplore::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGExplore Bad Tile Array Size %d\n", mBadTiles.Size());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGExplore Tile Location X: %d\n", mTileLocation.GetX());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGExplore Tile Location Y: %d\n", mTileLocation.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGExplore Search Radius %d\n", mSearchRadius);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGExplore No UnExplored Areas flag %d\n", mNoUnexploredAreas == true);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGExplore No NonVisible Areas flag %d\n", mNoNonVisibleAreas == true);
}

S32 EEUGExplore::FUN_0060aa2a()
{
    return mBadTiles.Size() + mTileLocation.GetX() + mTileLocation.GetY() + mSearchRadius +
           (mNoUnexploredAreas == true) + (mNoNonVisibleAreas == true);
}

EEUnitGoal *EEUGExplore::FUN_0060a9cf()
{
    return new EEUGExplore(GetUnknown1c());
}

void EEUGExplore::FUN_0060f2f4(UWideString &text)
{
    text += "Explore:";
}

void EEUGExplore::FUN_0060aaa1(UWideString &text)
{
    text += "Exploring";
}

void EEUGExplore::FUN_0060f318(GE3DPoint &point)
{
    KEPT half = 0.5f;
    point.SetX(mTileLocation.GetX() + half);
    point.SetY(mTileLocation.GetY() + half);
}

void EEUGExplore::FUN_0060aaf0(GE3DPoint &location)
{
    EEWorld::DAT_00918300.GetMap()->FUN_0051200b(mTileLocation.GetX(), mTileLocation.GetY(), location);
}

void EEUGExplore::FUN_0060ab08(EEComplexUnit *unit)
{
    std::vector<EEUnit *> units;

    if (unit->GetState() == kStateFindUnexploredArea) {
        if (!mNoUnexploredAreas && unit->mClass->mFamily == 9) {
            FUN_006363cd(59, unit->mPlayer->mPlayerNumber, units);
            mNoUnexploredAreas = units.size() > 0;
            mNoNonVisibleAreas = units.size() > 0;
        }
        FUN_0060eda9(unit);
        FUN_004c2085(0);
    }
}

// Looks through squares around the unit, each five tiles further than the last time, for a tile that the player
// hasn't seen (or doesn't see, once all is explored) and that the unit gets to. When there's none as far as it may go,
// any tile of the continent will do.
bool EEUGExplore::FUN_0060eda9(EEComplexUnit *unit)
{
    Passable_0061e60c passable;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    std::vector<U2DPoint<S32> > tiles;
    bool isFound = false;
    U2DPoint<S32> from;
#ifdef PORT
    // in the air, over the whole map: but planes don't leave their planet
    bool isFree = (unit->mClass->mTerrain & kUnitInAir)
                  && !(IsConquest() && DAT_00917bc8.HasSpace() && !unit->mUpgrade->CanEnter(kTerrainSpace));
#define GOES_ANYWHERE(unit) isFree
#else
#define GOES_ANYWHERE(unit) ((unit)->mClass->mTerrain & kUnitInAir)
#endif

    if (!unit->GetPlayer()->Slot74())
        mNoUnexploredAreas = true;
    if (!mNoNonVisibleAreas)
        mNoNonVisibleAreas = unit->mPlayer->mUnknown465;
    if (!mNoNonVisibleAreas && !mNoUnexploredAreas) {
        from = unit->GetTilePoint();
        if ((from.GetX() == -10000 || from.GetY() == -10000) && unit->mUnknown1d8 != NULL)
            from = unit->mUnknown1d8->GetTilePoint();
        if (!(from == mTileLocation))
            mBadTiles.Insert(mTileLocation);

        RTSPlayer *player = unit->mPlayer;
        EEAIPathArea *area;
        U32 radius;
        U32 furthest;
        if ((unit->mActiveGroup == NULL || unit->mActiveGroup->FUN_0055d82a() < 5)
            && (area = DAT_00917bc8.FUN_00492948(unit)) != NULL) {
            furthest = URound((KEPT)sqrt((KEPT)(area->mHull.GetBounds().GetWidth() * area->mHull.GetBounds().GetWidth())
                                          + (KEPT)(area->mHull.GetBounds().GetHeight() * area->mHull.GetBounds().GetHeight())));
        } else {
            furthest = 30;
        }
        U32 sight = URound(unit->mUpgrade->mLineOfSight);
        mSearchRadius += 5;
        mSearchRadius = furthest < mSearchRadius + sight ? furthest - sight : mSearchRadius;

        for (radius = sight + mSearchRadius - 5; !isFound && radius < sight + mSearchRadius; radius++) {
            FUN_00633338(from.GetX(), from.GetY(), radius, tiles);
            FUN_0042f21c(tiles.begin(), tiles.end());
            for (S32 i = tiles.size() - 1; i >= 0 && !isFound; i--) {
                mTileLocation = tiles[i];
                RTSTile *tile = map->FUN_004039ac(mTileLocation);
                if (tile != NULL && !map->FUN_00492878(mTileLocation)
                    && (!mNoUnexploredAreas ? !tile->FUN_00404a8a(player) : !tile->FUN_0044e46e(player))
                    && !GOES_ANYWHERE(unit)) {
                    KEPT half = 0.5f;
                    GE3DPoint middle;
                    middle.SetX(mTileLocation.GetX() + half);
                    middle.SetY(mTileLocation.GetY() + half);
                    if (!mBadTiles.Contains(mTileLocation)
                        && (unit->mActiveGroup == NULL || !unit->mActiveGroup->FUN_005df23d(middle))) {
                        if (FUN_0062c7c8(mTileLocation, unit)) {
                            bool isClear = false;
                            unit->mClass->FUN_0061e60c(unit, passable);
                            EEAutoPathRequest *request = DAT_00917d00.FUN_004a15e7(
                                unit->mPlayer->GetPlayerNumber(), from, mTileLocation, passable, kSearchLand, 10, NULL, true);
                            std::vector<U2DPoint<S32> > &way = request->mWay;
                            if (way.size() > 0) {
                                EEAIPathSubSector *end = DAT_00917bc8.GetSubSectorAt(way.back());
                                EEAIPathSubSector *goal = DAT_00917bc8.GetSubSectorAt(mTileLocation);
                                isClear = end == goal;
                                if (!isClear && end != NULL && goal != NULL && end->FUN_0041e7c3(goal))
                                    isClear = end->FUN_0042eae8(goal, passable);
                            }
                            request->Dereference();
                            if (!isClear)
                                isClear = DAT_00917bc8.FUN_005f84d8(mTileLocation) == DAT_00917bc8.FUN_005f84d8(from);
                            if (!isClear)
                                mBadTiles.Insert(mTileLocation);
                            else
                                isFound = true;
                        } else {
                            mBadTiles.Insert(mTileLocation);
                        }
                    }
                }
            }
        }
        if (!isFound && radius < furthest)
            goto done;                              // the next time further away
    }
    if (!isFound) {
        if (unit->mActiveGroup == NULL || unit->mActiveGroup->FUN_0055d82a() < 5)
            mNoUnexploredAreas = true;
        const U32 &tileX = unit->mTileX;
        const U32 &tileY = unit->mTileY;
        if (DAT_00917bc8.IsOnMap(tileX, tileY)) {
            EEAIContinent *continent;
            if (GOES_ANYWHERE(unit))
                continent = dynamic_cast<EEAIContinent *>(DAT_00917bc8.FUN_00426168(0, gPhysicsThread->mRandom));
            else
                continent = DAT_00917bc8.FUN_0042c49a(unit);
            if (continent != NULL)
                mTileLocation = continent->FUN_004115b4();
        } else {
            S32 x = gPhysicsThread->FUN_005531c2(0, EEWorld::DAT_00918300.GetMap()->mPlayableWidth - 1);
            S32 y = gPhysicsThread->FUN_005531c2(0, EEWorld::DAT_00918300.GetMap()->mPlayableHeight - 1);
            mTileLocation.SetY(y);
            mTileLocation.SetX(y + x);
            mTileLocation.SetY(mTileLocation.GetY() + EEWorld::DAT_00918300.GetMap()->mPlayableHeight - x);
        }
        mSearchRadius = 0;
        isFound = true;
    }
    mSearchRadius = 0;

    {
        EEUnit *target = FUN_0062ebd2(unit);
        if (target != NULL)
            unit->GetPlayer()->FUN_0055609b(target);
        if (unit->mActiveGroup != NULL) {
            KEPT half = 0.5f;
            GE3DPoint middle;
            middle.SetX(mTileLocation.GetX() + half);
            middle.SetY(mTileLocation.GetY() + half);
            unit->mActiveGroup->FUN_005df33d(unit, middle);
        }
    }
done:
    return isFound;
}

S32 EEUGExplore::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    U2DPoint<S32> tile;
    U32 count = 0;

    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK) {
        result = file.Read(count);
        mBadTiles.Clear();
        for (U32 i = 0; i < count && result == keseOK; i++) {
            result = tile.Load(file);
            mBadTiles.Insert(tile);
        }
        if (result == keseOK) {
            result = mTileLocation.Load(file);
            if (result == keseOK) {
                result = file.Read(mNoUnexploredAreas);
                if (result == keseOK) {
                    result = file.Read(mNoNonVisibleAreas);
                    if (result == keseOK)
                        result = file.Read(mSearchRadius);
                }
            }
        }
    }
    return result;
}

// The bad tiles aren't saved, though their list is made
S32 EEUGExplore::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    std::vector<U2DPoint<S32> > tiles;

    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    mBadTiles.BuildPointList(tiles, 1);
    if (result == keseOK) {
        U32 count = 0;
        result = file.Write(count);
        if (result == keseOK) {
            result = mTileLocation.Save(file);
            if (result == keseOK) {
                result = file.Write(mNoUnexploredAreas);
                if (result == keseOK) {
                    result = file.Write(mNoNonVisibleAreas);
                    if (result == keseOK)
                        result = file.Write(mSearchRadius);
                }
            }
        }
    }
    return result;
}

bool EEUGExplore::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    bool result;

    switch (trigger) {
    case kTriggerNoUnexploredAreasLeft:
        result = false;
        break;
    case kTriggerSearchingForAreaToExplore:
        result = mSearchRadius != 0;
        break;
    default:
        result = EEUnitGoal::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

bool EEUGExplore::FUN_0060f599()
{
    return mNoUnexploredAreas;
}

bool EEUGExplore::FUN_0060f59d()
{
    return mNoNonVisibleAreas;
}

S32 EEUGExplore::FUN_004c2099()
{
    return kStateFindUnexploredArea;
}
