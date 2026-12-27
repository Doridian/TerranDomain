#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUGLoadContainer.h"

#include "../lle/FSFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/UMath.h"
#include "../lle/UWideString.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEUCTransport.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "UnitFunctions.h"

// By id, for all machines of a game to have the same order.
struct Before_00613d6c {
    bool operator()(EEComplexUnit *first, EEComplexUnit *second) const { return first->mUnitID < second->mUnitID; }
};

EEUGLoadContainer::EEUGLoadContainer(unsigned char kind, EEComplexUnit *container,
                                     const UReferenceContainer<EEComplexUnit *> &units,
                                     const U2DPoint<S32> &containerTile, const U2DPoint<S32> &unitTile, float distance,
                                     bool unknown1c)
    : EEUnitGoal(kind, unknown1c), mActualDestination(0.0f, 0.0f, 0.0f)
{
    mContainer = container;
    mContainer->Reference();
    mMinimumLoadingDistanceSquared = distance;
    FUN_00613252(units);
    mContainerRendezvousTile = containerTile;
    mLoadableUnitRendezvousTile = unitTile;
}

EEUGLoadContainer::EEUGLoadContainer(unsigned char kind, EEComplexUnit *container, std::vector<EEComplexUnit *> &units,
                                     bool unknown1c)
    : EEUnitGoal(kind, unknown1c), mActualDestination(0.0f, 0.0f, 0.0f)
{
    mContainer = container;
    mContainer->Reference();
    units.size(), units.size();         // no code, but less is inlined after it (docs/DECOMPILING.md)
    std::vector<EEComplexUnit *>::iterator end;
    std::sort(units.begin(), units.end(), Before_00613d6c());
    end = std::unique(units.begin(), units.end());
    units.erase(end, units.end());
    FUN_00613277(units);
}

EEUGLoadContainer::EEUGLoadContainer(unsigned char kind, bool unknown1c)
    : EEUnitGoal(kind, unknown1c), mActualDestination(0.0f, 0.0f, 0.0f)
{
    mMinimumLoadingDistanceSquared = 0.0f;
    mContainer = NULL;
}

EEUGLoadContainer::~EEUGLoadContainer()
{
    if (mContainer != NULL)
        mContainer->FUN_004fcad3();
    FUN_00613419();
}

void EEUGLoadContainer::FUN_0061321d(EEComplexUnit *unit)
{
    if (!mLoadableUnits.Contains(unit))
        mLoadableUnits.Add(unit);
}

void EEUGLoadContainer::FUN_00613252(const UReferenceContainer<EEComplexUnit *> &units)
{
    for (std::vector<EEComplexUnit *>::const_iterator unit = units.mItems.begin(); unit != units.mItems.end(); ++unit)
        FUN_0061321d(*unit);
}

void EEUGLoadContainer::FUN_00613277(std::vector<EEComplexUnit *> &units)
{
    for (std::vector<EEComplexUnit *>::iterator unit = units.begin(); unit != units.end(); ++unit)
        FUN_0061321d(*unit);
}

void EEUGLoadContainer::FUN_0061329c()
{
    if (FUN_006143d7() == 0)
        FUN_00613419();
}

void EEUGLoadContainer::FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location)
{
    std::vector<U2DPoint<S32> > tiles;
    GE3DPoint middle(0.0f, 0.0f, 0.0f);
    U2DPoint<S32> tile(0, 0);
    EEUCTransport *transport = dynamic_cast<EEUCTransport *>(mContainer->GetClass());

    if (unit == mContainer)
        tile = mContainerRendezvousTile;
    else
        tile = mLoadableUnitRendezvousTile;
    EEWorld::DAT_00918300.GetMap()->FUN_0051200b(tile.GetX(), tile.GetY(), middle);
    if (unit != mContainer) {
        if (FUN_00613666(unit) && transport != NULL && transport->FUN_006090ed(mContainer, unit)) {
            unit->mModel.GetLocation().GetPosition(location);
        } else if (transport != NULL) {
            transport->FUN_0060a00f(unit, mContainer, middle, location);
        } else {
            FUN_0062c315(unit, mContainer, 1, false, false, tiles);
            if (!FUN_0062c697(tiles, unit, mContainer, false, location))
                location = middle;
        }
    } else {
        location = middle;
    }
    mActualDestination = location;
    if (unit->mActiveGroup != NULL)
        unit->mActiveGroup->FUN_005df33d(unit, location);
}

void EEUGLoadContainer::FUN_00613419()
{
    mLoadableUnits.Clear();
}

void EEUGLoadContainer::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Actual Destination X: %6.6f\n", mActualDestination.GetX());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Actual Destination Y: %6.6f\n", mActualDestination.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Actual Destination Z: %6.6f\n", mActualDestination.GetZ());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Loadable Unit List Size is %d\n",
            mLoadableUnits.FUN_0040dd91());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Container Unit ID is #%08x\n",
            mContainer != NULL ? mContainer->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Container Rendevous Tile X is %d\n",
            mContainerRendezvousTile.GetX());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Container Rendevous Tile Y is %d\n",
            mContainerRendezvousTile.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Loadable Unit Rendevous Tile X is %d\n",
            mLoadableUnitRendezvousTile.GetX());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Loadable Unit Rendevous Tile Y is %d\n",
            mLoadableUnitRendezvousTile.GetY());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLoadContainer - Minimum Loading Distance Squared is %6.6f\n",
            mMinimumLoadingDistanceSquared);
    EEUnitGoal::DumpOOSInformation(file);
}

S32 EEUGLoadContainer::FUN_0060aa2a()
{
    float value;
    S32 sum;

    value = mActualDestination.GetX();
    sum = *(S32 *)&value;
    value = mActualDestination.GetY();
    sum += *(S32 *)&value;
    value = mActualDestination.GetZ();
    sum += mLoadableUnits.FUN_0040dd91() + *(S32 *)&value;
    S32 other = (mContainer != NULL ? mContainer->mUnitID : 0) + mContainerRendezvousTile.GetX() +
                mContainerRendezvousTile.GetY() + mLoadableUnitRendezvousTile.GetX() +
                mLoadableUnitRendezvousTile.GetY();
    value = mMinimumLoadingDistanceSquared;
    sum += other + *(S32 *)&value;
    return sum + EEUnitGoal::FUN_0060aa2a();
}

void EEUGLoadContainer::FUN_0060aaa1(UWideString &text)
{
    UWideString line;
    sprintf(line, "Load Container.\n");
    if (mContainer != NULL) {
        sprintf(line, "Container: %s, (%d,%d)\n", (const char *)mContainer->mClass->mName, mContainer->mTileX,
                mContainer->mTileY);
        text += line;
    }
    sprintf(line, "Passengers: %d\n", mLoadableUnits.FUN_0040dd91());
    text += line;
    if (mLoadableUnits.FUN_0040dd91() > 0) {
        for (std::vector<EEComplexUnit *>::iterator unit = mLoadableUnits.mItems.begin();
             unit != mLoadableUnits.mItems.end(); ++unit) {
            sprintf(line, "%s at %d,%d\n", (const char *)(*unit)->mClass->mName, (*unit)->mTileX, (*unit)->mTileY);
            text += line;
        }
    }
    sprintf(line, "ContainerRendezvous:(%d,%d)\nLoadableUnitRendezvous:(%d,%d)\nMinLoadingDistance:%.4f\n",
            mContainerRendezvousTile.GetX(), mContainerRendezvousTile.GetY(), mLoadableUnitRendezvousTile.GetX(),
            mLoadableUnitRendezvousTile.GetY(), mMinimumLoadingDistanceSquared);
    text += line;
}

bool EEUGLoadContainer::FUN_00613666(EEComplexUnit *unit)
{
    std::vector<EEComplexUnit *>::iterator where;
    bool result = false;
    S32 x = 0;
    S32 y = 0;
    EEUnit *between;

    if (mLoadableUnits.FUN_00664fda(unit, where) && unit != NULL && mContainer != NULL &&
        mContainer->FUN_00406d5e(unit) <= mMinimumLoadingDistanceSquared)
        result = !FUN_00637d65(unit->GetTileX(), unit->GetTileY(), mContainer->GetTileX(), mContainer->GetTileY(),
                               &between, &x, &y);
    return result;
}

void EEUGLoadContainer::FUN_0060aaf0(GE3DPoint &location)
{
    location = mActualDestination;
}

void EEUGLoadContainer::FUN_0060ab08(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateLoadIntoContainer:
        if (FUN_00613666(unit))
            FUN_00614484(unit);
        break;
    case kStateMoveToRendezvous:
        return;
    case kStatePickedUpLoadableUnits:
        return;
    case kStateGetContainerProgress:
        return;
    case kStateGetNextTransportWaypoint:
        return;
    case kStateReacquireLoadContainer:
        return;
    case kStateCannotReachContainer:
        {
            EEUGLoadContainer *goal = dynamic_cast<EEUGLoadContainer *>(mContainer->GetUnknown1ec());
            goal->FUN_00613a4c(unit);
        }
        FUN_00613a4c(unit);
        break;
    case kStateReacquireGoal:
    case kStateWaitForPassengers:
    case kStateWaitForTransport:
        unit->SetPhysicsAction(3);
        if (unit->mAnimation != 7 && unit->mAnimation != 8) {
            if (gPhysicsThread->mRandom.Generate() >= 0.5f && !unit->mUpgrade->mField_219)
                unit->FUN_005efd6d(8, -1, false);
            else
                unit->FUN_005efd6d(7, -1, false);
        }
        break;
    case kStateBumpExtraLoadableUnits:
        FUN_0061329c();
        break;
    }
}

S32 EEUGLoadContainer::FUN_0061382c(U32 major, U32 minor, FSFile &file, const UString &id)
{
    U32 count = 0;
    U32 unitID = -1;
    GE2DPoint point(0.0f, 0.0f);

    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK)
        result = file.Read(unitID);
    mContainer = (EEComplexUnit *)unitID;
    if (result == keseOK) {
        result = file.Read(count);
        if (result == keseOK) {
            FUN_00613419();
            for (U32 i = 0; i < count && result == keseOK; i++) {
                result = file.Read(unitID);
                if (result == keseOK)
                    mUnknown34.push_back(unitID);
            }
            if (result == keseOK)
                result = file.Read(mMinimumLoadingDistanceSquared);
        }
    }
    if (major == 0 && minor < 221) {
        if (result == keseOK) {
            result = point.Load(file);
            mContainerRendezvousTile.SetX(UMFloor(point.GetX()));
            mContainerRendezvousTile.SetY(UMFloor(point.GetY()));
            mLoadableUnitRendezvousTile = mContainerRendezvousTile;
            if (result == keseOK)
                result = mActualDestination.Load(file);
        }
    } else {
        if (result == keseOK) {
            result = mActualDestination.Load(file);
            if (result == keseOK) {
                result = mContainerRendezvousTile.Load(file);
                if (result == keseOK)
                    result = mLoadableUnitRendezvousTile.Load(file);
            }
        }
    }
    return result;
}

void EEUGLoadContainer::FUN_00613982(std::vector<EEComplexUnit *>::iterator where)
{
    mLoadableUnits.FUN_0055d34b(where);
}

void EEUGLoadContainer::FUN_0060cace(EEComplexUnit *unit)
{
    if (mContainer != NULL && unit != mContainer && unit->mUnknown1d8 == NULL) {
        EEUGLoadContainer *goal = dynamic_cast<EEUGLoadContainer *>(mContainer->GetUnknown1ec());
        if (goal != NULL && goal->FUN_00613cf3(unit))
            goal->FUN_00613a4c(unit);
    }
}

S32 EEUGLoadContainer::FUN_0060b3ee(U32 major, U32 minor)
{
    S32 result = keseOK;

    EEUnit *container = EEWorld::DAT_00918300.GetUnit((U32)mContainer);
    if (container != NULL) {
        mContainer = container->mComplexUnit;
        mContainer->Reference();
        for (std::vector<U32>::iterator id = mUnknown34.begin(); id != mUnknown34.end(); ++id) {
            EEUnit *unit = EEWorld::DAT_00918300.GetUnit(*id);
            if (unit != NULL && unit->mComplexUnit != NULL)
                FUN_0061321d(unit->mComplexUnit);
        }
    } else {
        mContainer = NULL;
        result = 3;
    }
    mUnknown34.clear();
    return result;
}

void EEUGLoadContainer::FUN_00613a4c(EEComplexUnit *unit)
{
    mLoadableUnits.FUN_0055ceef(unit);
}

S32 EEUGLoadContainer::FUN_00613a5c(U32 major, U32 minor, FSFile &file, const UString &id)
{
    U32 count = mLoadableUnits.FUN_0040dd91();

    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK) {
        U32 unitID = mContainer->mUnitID;
        result = file.Write(unitID);
        if (result == keseOK) {
            result = file.Write(count);
            if (result == keseOK) {
                for (std::vector<EEComplexUnit *>::iterator unit = mLoadableUnits.mItems.begin();
                     unit != mLoadableUnits.mItems.end(); ++unit) {
                    unitID = (*unit)->mUnitID;
                    result = file.Write(unitID);
                }
                if (result == keseOK) {
                    result = file.Write(mMinimumLoadingDistanceSquared);
                    if (result == keseOK) {
                        result = mActualDestination.Save(file);
                        if (result == keseOK) {
                            result = mContainerRendezvousTile.Save(file);
                            if (result == keseOK)
                                result = mLoadableUnitRendezvousTile.Save(file);
                        }
                    }
                }
            }
        }
    }
    return result;
}

bool EEUGLoadContainer::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    U2DPoint<S32> tile(0, 0);
    bool result;

    switch (trigger) {
    case kTriggerContainerHasLostGoal: {
        EEUGLoadContainer *goal = dynamic_cast<EEUGLoadContainer *>(mContainer->GetUnknown1ec());
        if (goal == NULL || !goal->HasUnit(unit))
            result = true;
        else
            result = false;
        break;
    }
    case kTriggerContainerHasNoMoreWaypoints:
        if (mContainer->mHitPoints > 0 && mContainer->mWaypoints.size() == 0)
            result = true;
        else
            result = false;
        break;
    case kTriggerContainerIsDead:
        if (mContainer == NULL || mContainer->mHitPoints <= 0)
            result = true;
        else
            result = false;
        break;
    case kTriggerContainerIsFull:
        result = FUN_006143d7() <= 0;
        break;
    case kTriggerContainerIsIdle:
        if (mContainer->mHitPoints > 0 && mContainer->GetState() == kStateIdle)
            result = true;
        else
            result = false;
        break;
    case kTriggerExtraLoadableUnitsBumped:
        result = FUN_006143ca() == 0;
        break;
    case kTriggerMoreLoadableUnitsToPickUp:
        if (FUN_006143d7() > 0 && mLoadableUnits.FUN_0040dd91() > 0)
            result = true;
        else
            result = false;
        break;
    case kTriggerNoMoreLoadableUnitsToPickUp:
        if (FUN_006143d7() == 0 || mLoadableUnits.FUN_0040dd91() == 0)
            result = true;
        else
            result = false;
        break;
    case kTriggerHaveReachedRendezvousPoint:
        if (unit == mContainer)
            tile = mContainerRendezvousTile;
        else
            tile = mLoadableUnitRendezvousTile;
        if (unit->FUN_0060a845(tile) <= 1.0f)
            result = true;
        else
            result = false;
        break;
    case kTriggerHaveNotReachedRendezvousPoint:
        if (unit == mContainer)
            tile = mContainerRendezvousTile;
        else
            tile = mLoadableUnitRendezvousTile;
        if (unit->FUN_0060a845(tile) > 1.0f)
            result = true;
        else
            result = false;
        break;
    default:
        result = EEUnitGoal::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

bool EEUGLoadContainer::FUN_00613cf3(EEComplexUnit *unit)
{
    return mLoadableUnits.Contains(unit);
}

void EEUGLoadContainer::FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by)
{
    bool isSamePlayer = false;

    if (unit->mPlayer == other->mPlayer)
        isSamePlayer = true;
    if (mContainer == unit && isSamePlayer) {
        mContainer->FUN_004fcad3();
        mContainer = other;
        mContainer->Reference();
    }
    if (mLoadableUnits.Contains(unit)) {
        if (isSamePlayer)
            FUN_0061321d(other);
        FUN_00613a4c(unit);
    }
}

void EEUGLoadContainer::FUN_00614060(EEComplexUnit *unit)
{
    FUN_0061321d(unit);
}
