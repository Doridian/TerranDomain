#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUGGather.h"

#include "../lle/FSFile.h"
#include "../lle/UMath.h"
#include "../lle/UWideString.h"
#include "EEAIContinentManager.h"
#include "EEAIPathSubSector.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEGameVariant.h"
#include "EEMap.h"
#include "EEUCBasicCitizen.h"
#include "EEUCNavalCitizen.h"
#include "EEUGAttackUnit.h"
#include "EEUGBuildRepair.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "RTSPhysics.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

#include <algorithm>

const UString EEUGGather::sDataStringID("EEUGGather-Data");

// dbobjects.index of some
const U32 kGranary = 43;
const U32 kFarm = 42;

inline float GetDistanceSquared(float x, float y, float toX, float toY)
{
    return (y - toY) * (y - toY) + (x - toX) * (x - toX);
}

// The tiles in the order of how far they are from where a unit is: the
// farthest first. Not compiled with optimization in the original.
struct Farther_0060f5ea {
    Farther_0060f5ea(EEComplexUnit *unit, const U2DPoint<S32> &tile);
    bool operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const;

    U2DPoint<float> mLocation;
    U2DPoint<S32> mTile;
    U16 mUnknown10;
    EEComplexUnit *mUnit;
};

#pragma optimize("", off)
bool Farther_0060f5ea::operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const
{
    float leftDistance = mLocation.DistanceToSquared(U2DPoint<float>(left.GetX(), left.GetY()));
    float rightDistance = mLocation.DistanceToSquared(U2DPoint<float>(right.GetX(), right.GetY()));
    return leftDistance > rightDistance;
}
#pragma optimize("", on)

// The tiles in the order of how far they are from another
struct Nearer_0060f67c {
    Nearer_0060f67c(const U2DPoint<S32> &tile);
    bool operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const;

    U2DPoint<S32> mTile;
};

bool Nearer_0060f67c::operator()(const U2DPoint<S32> &left, const U2DPoint<S32> &right) const
{
    return mTile.DistanceToSquared(left) < mTile.DistanceToSquared(right);
}

EEUGGather::EEUGGather(EEUnit *resource, EEComplexUnit *storage, bool unknown1c)
    : EEUnitGoal(kGoalGather, unknown1c)
{
    mResourceTarget = resource;
    if (resource != NULL)
        resource->Reference();
    mStorageTarget = storage;
    if (storage != NULL)
        storage->Reference();
    if (resource != NULL)
        EEWorld::DAT_00918300.GetMap()->FUN_0051200b(resource->mTileX, resource->mTileY, mActualDestination);
    else if (storage != NULL)
        EEWorld::DAT_00918300.GetMap()->FUN_0051200b(storage->mTileX, storage->mTileY, mActualDestination);
    mWaitingArea = mActualDestination;
    mIsGathering = false;
    mIsWaiting = false;
}

EEUGGather::~EEUGGather()
{
    if (mResourceTarget != NULL) {
        mResourceTarget->FUN_004fcad3();
        mResourceTarget = NULL;
    }
    if (mStorageTarget != NULL) {
        mStorageTarget->FUN_004fcad3();
        mStorageTarget = NULL;
    }
    mIsGathering = true;
}

void EEUGGather::FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<EEUnit *> resources;
    std::vector<EEUnit *> storages;
    EEUCBasicCitizen *citizen = (EEUCBasicCitizen *)unit->mClass;

    if (mIsWaiting) {
        location = mWaitingArea;
    } else if (mIsGathering && mResourceTarget != NULL) {
        if (mResourceTarget->mClass->mIndex == kFarm) {
            FUN_00635629(mResourceTarget, tiles);
            if (mStorageTarget != NULL && (mStorageTarget->mClass->mIndex == 698 || mStorageTarget->mClass->mIndex == 52))
                std::sort(tiles.begin(), tiles.end(), Nearer_0060f67c(mStorageTarget->FUN_00409823()));
            else
                std::sort(tiles.begin(), tiles.end(), Nearer_0060f67c(unit->FUN_00409823()));
            // the middle of the nearest
            location.SetX(tiles.front().GetX());
            location.SetX(location.GetX() + 0.5f);
            location.SetY(tiles.front().GetY());
            location.SetY(location.GetY() + 0.5f);
        } else {
            resources.clear();
            while (mResourceTarget != NULL && !FUN_0063286b(unit, mResourceTarget, location) &&
                   (mResourceTarget->mResource == 3 ||
                    (mResourceTarget->mComplexUnit != NULL && mResourceTarget->mComplexUnit->mUpgrade->mSpeed > 0.0f))) {
                resources.push_back(mResourceTarget);
                FUN_0061133c(citizen->FUN_005ff50c(unit, mResourceTarget, mResourceTarget->GetResource(), resources));
            }
        }
        mActualDestination = location;
    } else if (mStorageTarget != NULL) {
        storages.clear();
        while (mStorageTarget != NULL && !FUN_00632a11(unit, mStorageTarget, location) &&
               std::find(storages.begin(), storages.end(), mStorageTarget) == storages.end()) {
            storages.push_back(mStorageTarget);
            FUN_0061135d(citizen->FUN_005ff597(unit, true));
        }
        mActualDestination = location;
    } else {
        location.SetX(unit->mTileX);
        location.SetY(unit->mTileY);
        location.SetZ(unit->mTile->GetHeight());
    }
    if (unit->mActiveGroup != NULL)
        unit->mActiveGroup->FUN_005df33d(unit, location);
}

bool EEUGGather::FUN_0060fa29(EEComplexUnit *unit)
{
    GE3DPoint location;
    std::vector<U2DPoint<S32> > tiles;
    bool result = false;

    if (mResourceTarget != NULL && unit->FUN_00489d06(mResourceTarget) <= 16.0f) {
        FUN_00636734(mResourceTarget, tiles);
        U2DPoint<S32> tile;
        tile.SetXY(unit->mTileX, unit->mTileY);
        if (std::find(tiles.begin(), tiles.end(), tile) != tiles.end())
            result = FUN_0062bfca(unit, unit->GetClass(), unit->mTileX, unit->mTileY, true, unit->mTileX, unit->mTileY, true,
                                  &location);
    }
    return result;
}

EEUnitGoal *EEUGGather::FUN_0060a9cf()
{
    EEUGGather *goal = new EEUGGather(mResourceTarget, mStorageTarget, GetUnknown1c());
    goal->mIsGathering = mIsGathering;
    goal->mIsWaiting = mIsWaiting;
    goal->mActualDestination = mActualDestination;
    goal->mWaitingArea = mWaitingArea;
    return goal;
}

void EEUGGather::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Waiting Area X: %6.6f\n", mWaitingArea.GetX());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Waiting Area Y: %6.6f\n", mWaitingArea.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Waiting Area Z: %6.6f\n", mWaitingArea.GetZ());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Actual Destination X: %6.6f\n", mActualDestination.GetX());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Actual Destination Y: %6.6f\n", mActualDestination.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Actual Destination Z: %6.6f\n", mActualDestination.GetZ());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Resource Target ID: #%08x\n",
            mResourceTarget != NULL ? mResourceTarget->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Storage Target ID: #%08x\n",
            mStorageTarget != NULL ? mStorageTarget->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Gathering Flag %d\n", mIsGathering == true);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGGather - Waiting Flag %d\n", mIsWaiting == true);
    EEUnitGoal::DumpOOSInformation(file);
}

S32 EEUGGather::FUN_0060aa2a()
{
    float value;
    S32 sum;

    value = mWaitingArea.GetX();
    sum = *(S32 *)&value;
    value = mWaitingArea.GetY();
    sum += *(S32 *)&value;
    value = mWaitingArea.GetZ();
    sum += *(S32 *)&value;
    value = mActualDestination.GetX();
    sum += *(S32 *)&value;
    value = mActualDestination.GetY();
    sum += *(S32 *)&value;
    value = mActualDestination.GetZ();
    sum += *(S32 *)&value;
    sum += mResourceTarget != NULL ? mResourceTarget->mUnitID : 0;
    sum += (mStorageTarget != NULL ? mStorageTarget->mUnitID : 0) + (mIsWaiting == true) + (mIsGathering == true);
    return sum + EEUnitGoal::FUN_0060aa2a();
}

void EEUGGather::FUN_0060fcb8(EEComplexUnit *unit)
{
    std::vector<EEUnit *> tried;
    std::vector<EEUnit *> unused;
    EEUCBasicCitizen *citizen = dynamic_cast<EEUCBasicCitizen *>(unit->GetClass());

    if ((unit->mResource == 0 && mResourceTarget != NULL) || mResourceTarget != NULL)
        FUN_0061133c(citizen->FUN_005ff50c(unit, mResourceTarget, mResourceTarget->GetResource(), tried));
    else
        FUN_0061133c(citizen->FUN_005ff50c(unit, NULL, unit->mResource, tried));
}

void EEUGGather::FUN_0060fd4b(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *> granaries;
    EEComplexUnit *farm = NULL;
    S32 distance = 1;

    if (FUN_0062fb49(mResourceTarget->GetComplexUnit(), granaries)) {
        for (std::vector<EEComplexUnit *>::iterator granary = granaries.begin(); granary != granaries.end(); ++granary) {
            if (farm != NULL)
                break;
            farm = FUN_0062fc5f((*granary)->GetComplexUnit(), true, &distance);
        }
        if (farm != NULL)
            FUN_00629ce5(farm, unit);
    }
}

void EEUGGather::FUN_0060fdca(EEComplexUnit *unit)
{
    bool isNeeded = true;
    U32 state = unit->GetState();
    if ((state == kStateFindStorage || state == kStateFindNewStorage) &&
        !unit->GetPlayer()->Slot74())
        isNeeded = !unit->GetPlayer()->mComputerPlayer->mCivilization->mResources->FUN_0048b367(unit);
    if (isNeeded) {
        EEUCBasicCitizen *citizen = dynamic_cast<EEUCBasicCitizen *>(unit->GetClass());
        EEComplexUnit *storage = citizen->FUN_005ff597(unit, unit->GetState() == kStateFindNewStorage);
        FUN_0061135d(NULL);
        if (storage != NULL)
            FUN_0061135d(storage);
    }
}

bool EEUGGather::FUN_0060fe7e(EEComplexUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> > others;
    Passable_0061e60c passable;
    bool result = false;
    GE3DPoint location;
    bool isKnown = false;

    FUN_00636734(mResourceTarget, tiles);
    Farther_0060f5ea farther(unit, U2DPoint<S32>(mResourceTarget->mTileX, mResourceTarget->mTileY));
    std::sort(tiles.begin(), tiles.end(), farther);
    EEAIPathSubSector *sector = DAT_00917bc8.FUN_0042c52f(mResourceTarget->GetTileX(), mResourceTarget->GetTileY());
    while (!result && !tiles.empty()) {
        EEAIPathSubSector *other = DAT_00917bc8.FUN_0042c52f(tiles.back());
        if (other == sector) {
            result = true;
        } else {
            U2DPoint<S32> at(unit->mTileX, unit->mTileY);
            if (at == tiles.back()) {
                result = true;
            } else if (sector->FUN_0041e7c3(other)) {
                if (!isKnown) {
                    unit->mClass->FUN_0061e60c(unit, passable);
                    isKnown = true;
                }
                if (passable.mIsPassable[other->mKind])
                    result = true;
            }
        }
        if (result == true) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(tiles.back());
            if (tile != NULL &&
                FUN_0062bfca(unit, unit->GetClass(), tiles.back().GetX(), tiles.back().GetY(), true, tiles.back().GetX(),
                             tiles.back().GetY(), true, &location)) {
                mWaitingArea = location;
                mWaitingArea.SetZ(tile->GetHeight());
            } else {
                result = false;
            }
        } else {
            others.push_back(tiles.back());
        }
        tiles.pop_back();
    }
    if (!result) {
        for (U32 i = 0; i < others.size() && !result; i++) {
            RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(others[i].GetX(), others[i].GetY());
            if (tile != NULL &&
                FUN_0062bfca(unit, unit->GetClass(), others[i].GetX(), others[i].GetY(), true, others[i].GetX(),
                             others[i].GetY(), true, &location)) {
                mWaitingArea = location;
                mWaitingArea.SetZ(tile->GetHeight());
                result = true;
            }
        }
    }
    return result;
}

Farther_0060f5ea::Farther_0060f5ea(EEComplexUnit *unit, const U2DPoint<S32> &tile) : mTile(tile)
{
    mUnit = unit;
    EEAIPathArea *area = DAT_00917bc8.FUN_00425cc3(tile);
    mUnknown10 = area != NULL ? area->mNumber : 0;
    mLocation.SetXY(unit->mModel.GetLocation().GetX(), unit->mModel.GetLocation().GetY());
}

void EEUGGather::FUN_0061029e(EEComplexUnit *unit)
{
    if (mResourceTarget == NULL)
        return;
    if (unit->mClass->mClassType == kClassNavalCitizen) {
        unit->FUN_005efd6d(11, -1, false);
    } else if (mResourceTarget->mClass->mClassType == kClassLandCitizen || mResourceTarget->mClass->mClassType == kClassLand) {
        if (mResourceTarget->mHitPoints > 0)
            unit->FUN_005efd6d(11, -1, false);
        else
            unit->FUN_005efd6d(10, -1, false);
    } else {
        switch (mResourceTarget->mResource) {
        case 2:
            if (mResourceTarget->mClass->mIndex == kFarm)
                unit->FUN_005efd6d(6, -1, false);
            else
                unit->FUN_005efd6d(10, -1, false);
            break;
        case 3:
            unit->FUN_005efd6d(3, -1, false);
            break;
        case 4:
        case 5:
        case 6:
            unit->FUN_005efd6d(9, -1, false);
            break;
        }
    }
    if (unit->mResource != mResourceTarget->mResource)
        unit->mResource = mResourceTarget->mResource;
    if (unit->mClass->mClassType != kClassNavalCitizen)
        unit->FUN_005f0b9c(mResourceTarget);
    S32 time = unit->mUpgrade->mTimes[FUN_00636c96(mResourceTarget)];
    if (mResourceTarget->mResource != 4)
        unit->SetUnknown2b8(URound(EEGameVariant::Get(EEWorld::DAT_00918300.mGameVariant)->GetField_c4() * time));
    else
        unit->SetUnknown2b8(time);
    unit->FUN_005e9770();
    unit->mUnknown1ec->FUN_004c2085(0);
    unit->SetPhysicsAction(6);
    unit->FUN_0054a55b(0.0f);
    GEOrientation &velocity = unit->mAngularVelocity;
    velocity.SetYaw(0.0f);
    velocity.SetPitch(0.0f);
    velocity.SetRoll(0.0f);
}

void EEUGGather::FUN_0060aa52(UWideString &text)
{
    UWideString line;

    if (mIsGathering) {
        text += "gather";
        if (mResourceTarget != NULL) {
            sprintf(line, "(uid %d, at %d,%d, type %d, amount %d)", mResourceTarget->mUnitID & 0xffffff,
                    mResourceTarget->mTileX, mResourceTarget->mTileY, mResourceTarget->mResource,
                    mResourceTarget->mResourceAmount);
            text += line;
        }
    } else {
        text += "dropoff";
        if (mResourceTarget != NULL) {
            sprintf(line, "(uid %d, at %d,%d)", mResourceTarget->mUnitID & 0xffffff, mResourceTarget->mTileX,
                    mResourceTarget->mTileY);
            text += line;
        }
    }
    text += ":";
}

void EEUGGather::FUN_0060aaa1(UWideString &text)
{
    UWideString line;

    if (mIsGathering) {
        text += "Gathering\n";
        if (mResourceTarget != NULL) {
            sprintf(line, "Unit: %s at (%d,%d)\nType:%d\nAmount:%d", (const char *)mResourceTarget->mClass->mName,
                    mResourceTarget->mTileX, mResourceTarget->mTileY, mResourceTarget->mResource,
                    mResourceTarget->mResourceAmount);
            text += line;
        }
    } else {
        text += "Dropping Off\n";
        if (mResourceTarget != NULL) {
            sprintf(line, "Unit: %s at (%d,%d)\n", (const char *)mResourceTarget->mClass->mName, mResourceTarget->mTileX,
                    mResourceTarget->mTileY);
            text += line;
        }
    }
}

void EEUGGather::FUN_0060aaf0(GE3DPoint &location)
{
    if ((!mIsGathering || mResourceTarget == NULL) && (mIsGathering || mStorageTarget == NULL) && mIsWaiting)
        location = mWaitingArea;
    else
        location = mActualDestination;
}

S32 EEUGGather::FUN_004c2099()
{
    if (mResourceTarget != NULL)
        return kStateMoveToWaitingArea;
    return mStorageTarget != NULL ? kStateMoveToStorage : kStateFindNewResource;
}

void EEUGGather::FUN_0060ab08(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateGatherResource:
        FUN_0061029e(unit);
        break;
    case kStateAddResourceToStorage:
        FUN_0062f4d3(unit, mStorageTarget);
        FUN_004c2085(0);
        break;
    case kStateFindNewResource:
        FUN_0060fcb8(unit);
        break;
    case kStateFindNewStorage:
    case kStateFindStorage:
        FUN_0060fdca(unit);
        break;
    case kStateMoveToWaitingArea:
        FUN_00610bb6(unit);
        break;
    case kStateNotifyWaitingCitizen:
        FUN_00610e1a(unit);
        break;
    case kStateWaitForOpenPosition:
        FUN_00611946(unit);
        break;
    case kStateFindFarm:
        FUN_0060fd4b(unit);
        break;
    case kStateMoveToResource:
        FUN_006106f9(unit);
        break;
    case kStateMoveToStorage:
        FUN_00610a3d(unit);
        break;
    }
}

S32 EEUGGather::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    U32 id;
    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK) {
        result = file.Read(id);
        if (result == keseOK) {
            mResourceTarget = (EEUnit *)id;
            result = file.Read(id);
            if (result == keseOK) {
                mStorageTarget = (EEComplexUnit *)id;
                result = file.Read(mIsGathering);
                if (result == keseOK) {
                    result = mWaitingArea.Load(file);
                    if (result == keseOK) {
                        result = file.Read(mIsWaiting);
                        if (result == keseOK)
                            result = mActualDestination.Load(file);
                    }
                }
            }
        }
    }
    return result;
}

void EEUGGather::FUN_006106f9(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *> units;
    std::vector<U2DPoint<S32> > tiles;
    GE3DPoint location;
    U2DPoint<S32> from;
    GE2DPoint center;
    U2DPoint<S32> to;
    EEUCBasicCitizen *citizen = dynamic_cast<EEUCBasicCitizen *>(unit->GetClass());

    if (unit->mResourceAmount > 0 && unit->mResource != mResourceTarget->mResource)
        unit->mResourceAmount = 0;
    if (mResourceTarget->mResource == 3 && !FUN_0063286b(unit, mResourceTarget, location)) {
        // the way to the tree is blocked: another of its forest that is on the way
        U16 number = DAT_00917bc8.FUN_006129b1(U2DPoint<S32>(mResourceTarget->GetTileX(), mResourceTarget->GetTileY()));
        EEAIPathArea *area = DAT_00917bc8.mPathAreas[number];
        if (area != NULL && area->mUnknown1c > 1) {
            center.SetX(mResourceTarget->mTileX);
            center.SetY(mResourceTarget->mTileY);
            FUN_00636262(center, unit->mUpgrade->GetLineOfSight(), units);
            EEComplexUnit *storage = NULL;
            for (S32 i = units.size() - 1; i >= 0; i--) {
                storage = units[i];
                if (storage->mPlayer == unit->mPlayer && storage->mClass->FUN_00404aee() && storage->FUN_005e911a(unit, 3))
                    break;
                storage = NULL;
            }
            if (storage == NULL)
                from.SetXY(unit->mTileX, unit->mTileY);
            else
                from.SetXY(storage->mTileX, storage->mTileY);
            to.SetXY(mResourceTarget->mTileX, mResourceTarget->mTileY);
            if (from.GetX() != to.GetX() || from.GetY() != to.GetY()) {
                from.FUN_004ea51e(to, 1.0f, tiles);
                EEUnit *tree = NULL;
                for (U32 i = 0; i < tiles.size() && tree == NULL; i++) {
                    S32 x = tiles[i].GetX();
                    S32 y = tiles[i].GetY();
                    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
                    if (tile != NULL) {
                        for (RTSTileUnit *node = tile->mFirstUnit; node != NULL && tree == NULL; node = node->mNext) {
                            EEUnit *other = (EEUnit *)node->mUnit;
                            if (other != NULL && other->mResource == 3 &&
                                unit->FUN_00616255(other, x, y, false, false) && citizen->FUN_005ffe43(unit, other)) {
                                U2DPoint<S32> at;
                                at.SetXY(x, y);
                                if (DAT_00917bc8.FUN_006129b1(at) == number)
                                    tree = other;
                            }
                        }
                    }
                }
                if (tree != NULL)
                    FUN_0061133c(tree);
            }
        }
    } else if (mResourceTarget->mClass->mFamily != 17) {
        unit->FUN_005f007a(mResourceTarget);
    }
    unit->SetPhysicsAction(0);
    mIsWaiting = false;
    mIsGathering = true;
}

void EEUGGather::FUN_00610a3d(EEComplexUnit *unit)
{
    GE2DPoint center;
    std::vector<U2DPoint<S32> > unused1;
    std::vector<EEComplexUnit *> units;
    std::vector<EEComplexUnit *> unused2;

    unit->SetPhysicsAction(0);
    if (mResourceTarget == NULL || mResourceTarget->mClass->mIndex != kFarm) {
        center.SetX(unit->mTileX);
        center.SetY(unit->mTileY);
        FUN_00636262(center, unit->mUpgrade->GetLineOfSight(), units);
        for (S32 i = units.size() - 1; i >= 0; i--) {
            EEComplexUnit *other = units[i];
            if ((other->mClass->mIndex == kGranary || other->mClass->mIndex == 35) && other->mPlayer == unit->mPlayer &&
                other->mHitPoints > 0 && !other->mUnknown340) {
                EEUGBuildRepair *goal = new EEUGBuildRepair(unit->GetPlayer(), other, false);
                if (goal != NULL) {
                    FUN_0061135d(other);
                    unit->FUN_005f05bd(goal, true, 0);
                    unit->mClass->FUN_0061ad41(unit);
                }
            }
        }
    }
    mIsGathering = false;
    mIsWaiting = false;
}

void EEUGGather::FUN_00610bb6(EEComplexUnit *unit)
{
    std::vector<U2DPoint<S32> > unused1;
    std::vector<EEUnit *> unused2;
    std::vector<EEUnit *> unused3;

    if (mResourceTarget->mClass->mUnknown619)
        return;
    unit->SetPhysicsAction(0);
    if (mResourceTarget->mClass->mFamily != 17 && mResourceTarget->mClass->mFamily != 18) {
        if (FUN_0060fe7e(unit)) {
            float half = mResourceTarget->mClass->mField_194 * 0.5f;
            float x = mResourceTarget->mTileX + half;
            float y = mResourceTarget->mTileY + half;
            unit->FUN_005f007a(NULL);
            float distance = GetDistanceSquared(unit->mModel.GetLocation().GetX(), unit->mModel.GetLocation().GetY(), x, y);
            if (!FUN_00610e56(unit, mResourceTarget) ||
                (distance > 36.0f && distance >= GetDistanceSquared(mWaitingArea.GetX(), mWaitingArea.GetY(), x, y))) {
                mIsGathering = false;
                mIsWaiting = true;
                return;
            }
            unit->FUN_005efcf0(kStateMoveToResource);
        } else {
            unit->FUN_005efcf0(kStateIdle);
        }
    } else if (mResourceTarget->mHitPoints > 0 && unit->mClass->FUN_00622017(kStateInitialAttackState) != NULL) {
        unit->FUN_005f05bd(new EEUGAttackUnit(unit, mResourceTarget, GetUnknown1c()), true, 0);
        unit->FUN_005efcf0(kStateInitialAttackState);
    } else {
        unit->FUN_005efcf0(kStateMoveToResource);
    }
    unit->mClass->FUN_0061ad41(unit);
}

EEComplexUnit *EEUGGather::FUN_00610d72(EEComplexUnit *unit)
{
    GE2DPoint center(unit->mTileX, unit->mTileY);
    std::vector<EEComplexUnit *> units;
    EEComplexUnit *result = NULL;

    FUN_00636262(center, 2.0f * unit->mUpgrade->GetLineOfSight(), units);
    for (S32 i = units.size() - 1; i >= 0; i--) {
        EEComplexUnit *other = units[i];
        if (other->mClass->mIndex == kGranary && other->mHitPoints > 0 && !other->mUnknown340) {
            result = other;
            break;
        }
    }
    return result;
}

void EEUGGather::FUN_00610e1a(EEComplexUnit *unit)
{
    if (mResourceTarget->mResource != 3 && mResourceTarget->mClass->mFamily != 17)
        unit->FUN_005f007a(NULL);
    unit->mUnknown1ec->FUN_004c2085(0);
    mIsGathering = false;
}

bool EEUGGather::FUN_00610e56(EEComplexUnit *unit, EEUnit *resource)
{
    std::vector<U2DPoint<S32> > sides;
    std::vector<U2DPoint<S32> > corners;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    U32 count;

    if (resource->mClass->mIndex == kFarm) {
        count = 1;
    } else {
        FUN_00630c3b(resource->mTileX, resource->mTileY, resource->mClass->mField_194, sides);
        FUN_00631425(false, resource->mTileX, resource->mTileY, resource->mClass->mField_194, corners);
        count = sides.size() * 2 + corners.size();
        U32 i;
        for (i = 0; i < sides.size(); i++) {
            RTSTile *tile = map->FUN_004039ac(sides[i].GetX(), sides[i].GetY());
            if (tile == NULL) {
                count--;
            } else {
                for (RTSTileUnit *node = tile->mFirstUnit; node != NULL; node = node->mNext) {
                    EEUnit *other = (EEUnit *)node->mUnit;
                    if (other != NULL && other->mClass->mClassType != kClassLandCitizen && other->mClass->mClassType != kClassNavalCitizen &&
                        !other->FUN_006167c7(unit))
                        count--;
                }
            }
        }
        for (i = 0; i < corners.size(); i++) {
            RTSTile *tile = map->FUN_004039ac(corners[i].GetX(), corners[i].GetY());
            if (tile == NULL) {
                count--;
            } else {
                for (RTSTileUnit *node = tile->mFirstUnit; node != NULL; node = node->mNext) {
                    EEUnit *other = (EEUnit *)node->mUnit;
                    if (other != NULL && other->mClass->mClassType != kClassLandCitizen && other->mClass->mClassType != kClassNavalCitizen &&
                        !other->FUN_006167c7(unit))
                        count--;
                }
            }
        }
        if (count >= (U32)DAT_00917bb0.GetField_10(22))
            count = DAT_00917bb0.GetField_10(22);
    }
    return EEWorld::DAT_00918300.FUN_0052e5f7(resource) < count;
}

void EEUGGather::FUN_00611065(EEComplexUnit *unit)
{
    EEWaypoint waypoint = unit->mWaypoints.back();
    GE3DPoint area;
    GE3DPoint location(waypoint.mLocation.GetX(), waypoint.mLocation.GetY(), waypoint.mLocation.GetZ());

    if (mIsWaiting) {
        area = mWaitingArea;
        if (waypoint.mLocation.GetZ() == 0.0f)
            area.SetZ(0.0f);
        mUnknown4 = location.DistanceToSquared(area) < 1.0f;
    } else {
        mUnknown4 = mIsGathering ? FUN_00611243(location, unit) : FUN_006113bd(location, unit);
    }
}

S32 EEUGGather::FUN_0060b3ee(U32 major, U32 minor)
{
    S32 result = keseOK;

    if ((S32)mResourceTarget != -1) {
        mResourceTarget = (EEUnit *)EEWorld::DAT_00918300.FUN_0053b889((U32)mResourceTarget);
        if (mResourceTarget != NULL)
            mResourceTarget->Reference();
        else
            result = 3;
    } else {
        mResourceTarget = NULL;
        mIsWaiting = false;
        mIsGathering = false;
    }
    if (result == keseOK && (S32)mStorageTarget != -1) {
        mStorageTarget = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.FUN_0053b889((U32)mStorageTarget));
        if (mStorageTarget != NULL)
            mStorageTarget->Reference();
        else
            result = 3;
    } else {
        mStorageTarget = NULL;
    }
    return result;
}

void EEUGGather::FUN_00628690(EEComplexUnit *unit)
{
    if (mResourceTarget != NULL)
        unit->FUN_005efcf0(kStateMoveToWaitingArea);
    else
        unit->FUN_005efcf0(kStateIdle);
    unit->mClass->FUN_0061ad41(unit);
}

bool EEUGGather::FUN_006111be(EEComplexUnit *unit)
{
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(unit->mTileX, unit->mTileY);
    bool result = tile->FUN_0051a037(mResourceTarget);
    if (mResourceTarget->mClass->mIndex != kFarm)
        result = FUN_00631634(unit, mResourceTarget);
    if (result && unit->mClass->mClassType != kClassNavalCitizen)
        unit->FUN_005f0b9c(mResourceTarget);
    return result;
}

bool EEUGGather::FUN_00611243(const GE3DPoint &location, EEComplexUnit *unit)
{
    if (mResourceTarget != NULL && FUN_00631777(location, unit, mResourceTarget))
        return true;
    return false;
}

S32 EEUGGather::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK) {
        U32 resourceID = mResourceTarget != NULL && mResourceTarget->mIsValid ? mResourceTarget->mUnitID : -1;
        U32 id = resourceID;
        result = file.Write(id);
        if (result == keseOK) {
            U32 storageID = mStorageTarget != NULL && mStorageTarget->mIsValid ? mStorageTarget->mUnitID : -1;
            id = storageID;
            result = file.Write(id);
            if (result == keseOK) {
                if (mResourceTarget == NULL || !mResourceTarget->mIsValid)
                    mIsGathering = false;
                result = file.Write(mIsGathering);
                if (result == keseOK) {
                    result = mWaitingArea.Save(file);
                    if (result == keseOK) {
                        if (mResourceTarget == NULL || !mResourceTarget->mIsValid)
                            mIsWaiting = false;
                        result = file.Write(mIsWaiting);
                        if (result == keseOK)
                            result = mActualDestination.Save(file);
                    }
                }
            }
        }
    }
    return result;
}

void EEUGGather::FUN_0061133c(EEUnit *resource)
{
    if (mResourceTarget != NULL)
        mResourceTarget->FUN_004fcad3();
    mResourceTarget = resource;
    if (resource != NULL)
        resource->Reference();
}

void EEUGGather::FUN_0061135d(EEComplexUnit *storage)
{
    if (mStorageTarget != NULL)
        mStorageTarget->FUN_004fcad3();
    mStorageTarget = storage;
    if (storage != NULL)
        storage->Reference();
}

bool EEUGGather::FUN_0061137e(EEComplexUnit *unit)
{
    float distance = mStorageTarget->mComplexUnit->FUN_00406d5e(unit);
    float radius = mStorageTarget->mClass->mInnerCollisionSphere;
    if (distance <= radius * radius * 1.4142135f)
        return true;
    return false;
}

bool EEUGGather::FUN_006113bd(const GE3DPoint &location, EEComplexUnit *unit)
{
    GE2DPoint point;
    bool result = false;

    if (mStorageTarget != NULL) {
        point.SetX(location.GetX());
        point.SetY(location.GetY());
        float distance = mStorageTarget->mComplexUnit->FUN_005ffec0(point);
        float radius = mStorageTarget->mClass->mInnerCollisionSphere * 1.4142135f;
        if (distance <= radius * radius)
            result = true;
        else
            result = false;
    }
    return result;
}

bool EEUGGather::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    U2DPoint<S32> tile;
    bool result = false;

    switch (trigger) {
    case kTriggerBlockedByWall: {
        S32 x;
        S32 y;
        S32 z;
        if (mIsGathering && mResourceTarget != NULL)
            result = FUN_00637f5a(unit, mResourceTarget, &x, &y, &z);
        else if (!mIsGathering && mStorageTarget != NULL)
            result = FUN_00637f5a(unit, mStorageTarget, &x, &y, &z);
        break;
    }
    case kTriggerResourceCapacityFilled:
        result = unit->mResourceAmount >= unit->mUpgrade->mCarryAmount;
        break;
    case kTriggerResourceCapacityEmpty:
        result = unit->mResourceAmount == 0;
        break;
    case kTriggerNewResourceFound:
        result = mResourceTarget != NULL;
        break;
    case kTriggerResourceDepleted:
        if (mResourceTarget == NULL || !mResourceTarget->mIsValid || mResourceTarget->mResourceAmount == 0)
            result = true;
        break;
    case kTriggerResourceInRange:
        if (mResourceTarget != NULL && mResourceTarget->mIsValid && FUN_006111be(unit))
            result = true;
        break;
    case kTriggerStorageInRange:
        if (mStorageTarget != NULL && mStorageTarget->mIsValid && FUN_0061137e(unit))
            result = true;
        break;
    case kTriggerStorageFound:
        result = mStorageTarget != NULL;
        break;
    case kTriggerStorageDestroyed:
        if (mStorageTarget == NULL || !mStorageTarget->mIsValid || mStorageTarget->mHitPoints == 0)
            result = true;
        break;
    case kTriggerResourceAccessible: {
        EEUCBasicCitizen *citizen = dynamic_cast<EEUCBasicCitizen *>(unit->GetClass());
        if (unit->mClass->mClassType == kClassLandCitizen) {
            if (mResourceTarget != NULL && mResourceTarget->mTile->mUnitCount != 1 &&
                DAT_00917bc8.FUN_0061296a(unit, mResourceTarget))
                result = citizen->FUN_005ffe43(unit, mResourceTarget);
        } else if (unit->mClass->mClassType == kClassNavalCitizen) {
            if (mResourceTarget != NULL && mResourceTarget->mTile->mUnitCount == 1 &&
                DAT_00917bc8.FUN_0061296a(unit, mResourceTarget))
                result = citizen->FUN_005ffe43(unit, mResourceTarget);
        }
        break;
    }
    case kTriggerWaitingAreaInRange:
        if (unit->GetTileX() == UMFloor(mWaitingArea.GetX()) && unit->GetTileY() == UMFloor(mWaitingArea.GetY()))
            result = true;
        break;
    case kTriggerResourceTargetIsTree:
        if (mResourceTarget != NULL && mResourceTarget->mResource == 3)
            result = true;
        break;
    case kTriggerOpenPositionAvailable:
        result = FUN_00610e56(unit, mResourceTarget);
        break;
    case kTriggerImAFarmer:
        if (mResourceTarget != NULL && mResourceTarget->mClass->mIndex == kFarm)
            result = true;
        break;
    case kTriggerFarmNotFound:
        result = true;
        break;
    case kTriggerCanUseThisTileAsWaitingArea:
        result = FUN_0060fa29(unit);
        break;
    case kTriggerGoalIsResource:
        result = mIsGathering;
        break;
    case kTriggerGoalIsStorage:
        if (!mIsGathering && !mIsWaiting)
            result = true;
        break;
    case kTriggerGoalIsWaitingArea:
        result = mIsWaiting;
        break;
    case kTriggerCannotPathToTarget:
        if (mIsGathering && mResourceTarget != NULL) {
            tile.SetX(mResourceTarget->mTileX);
            tile.SetY(mResourceTarget->mTileY);
        } else if (!mIsGathering && mStorageTarget != NULL) {
            tile.SetX(mStorageTarget->mTileX);
            tile.SetY(mStorageTarget->mTileY);
        } else if (mIsWaiting) {
            tile.SetX(UMFloor(mWaitingArea.GetX()));
            tile.SetY(UMFloor(mWaitingArea.GetY()));
        } else {
            break;
        }
        if (FUN_00635924(unit, tile, 16, false) == 10000.0f)
            result = true;
        break;
    default:
        result = EEUnitGoal::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

void EEUGGather::FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by)
{
    if (mStorageTarget == unit) {
        if (other->mPlayer == mStorageTarget->mPlayer) {
            mStorageTarget = (EEComplexUnit *)other;
            other->Reference();
        } else {
            mStorageTarget = NULL;
        }
        unit->FUN_004fcad3();
    }
}

void EEUGGather::FUN_0060d7a5(EEComplexUnit *unit)
{
    U32 before = unit->mAnimation;

    if (mResourceTarget == NULL)
        return;
    if (mResourceTarget->mHitPoints != 0 && mResourceTarget->mClass->mIndex != kFarm) {
        S32 attack = URound(unit->mUpgrade->mAttack);
        mResourceTarget->FUN_006172bc(unit, attack, 0, 1);
        if (mResourceTarget->mClass->mClassType == kClassLandCitizen || mResourceTarget->mClass->mClassType == kClassLand) {
            U32 animation = mResourceTarget->mHitPoints > 0 ? 11 : 10;
            if (animation != before)
                unit->FUN_005efd6d(animation, -1, false);
        }
    } else {
        if ((mResourceTarget->mClass->mClassType == kClassLandCitizen || mResourceTarget->mClass->mClassType == kClassLand) && before != 10)
            unit->FUN_005efd6d(10, -1, false);
        mResourceTarget->FUN_0061724d(1);
        unit->FUN_0061624b(1);
        unit->FUN_005f0224(mResourceTarget);
    }
    if (mResourceTarget->mClass->mUnknown619)
        mResourceTarget->FUN_00617841(unit);
    S32 time = unit->mUpgrade->mTimes[FUN_00636c96(mResourceTarget)];
    if (mResourceTarget->mResource != 4)
        unit->SetUnknown2b8(URound(EEGameVariant::Get(EEWorld::DAT_00918300.mGameVariant)->GetField_c4() * time));
    else
        unit->SetUnknown2b8(time);
}

void EEUGGather::FUN_00611946(EEComplexUnit *unit)
{
    std::vector<EEUnit *> tried;
    S32 range = URound(unit->mUpgrade->GetLineOfSight() * 5.0f);
    EEUCNavalCitizen *citizen = dynamic_cast<EEUCNavalCitizen *>(unit->GetClass());

    if (mResourceTarget != NULL &&
        (unit->GetPlayer()->mComputerPlayer == NULL || mResourceTarget->mClass->mIndex != kFarm)) {
        if (mResourceTarget->mClass->mIndex == 315) {
            EEUnit *next = citizen->FUN_005fef27(unit, mResourceTarget, mResourceTarget, range, mResourceTarget->GetResource(),
                                                 tried, true);
            if (next == NULL || next == mResourceTarget)
                return;
            FUN_0061133c(next);
            unit->FUN_005efcf0(kStateMoveToWaitingArea);
        } else {
            unit->SetPhysicsAction(4);
            unit->FUN_005f0b9c(mResourceTarget);
            if (gPhysicsThread->mRandom.Generate() >= 0.5f && !unit->mUpgrade->mField_219)
                unit->FUN_005efd6d(8, -1, false);
            else
                unit->FUN_005efd6d(7, -1, false);
            mIsGathering = false;
            return;
        }
    } else {
        unit->FUN_005efcf0(kStateIdle);
    }
    unit->mClass->FUN_0061ad41(unit);
}

Nearer_0060f67c::Nearer_0060f67c(const U2DPoint<S32> &tile) : mTile(tile)
{
}
