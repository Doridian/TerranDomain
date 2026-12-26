#include "EEUGExplore.h"

#include "../lle/FSFile.h"
#include "../lle/UWideString.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "UnitFunctions.h"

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
    float half = 0.5f;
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
