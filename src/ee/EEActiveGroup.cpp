#include "EEActiveGroup.h"

#include "../lle/UMath.h"
#include "EEAutoPathRequest.h"
#include "EEFormation.h"
#include "EEGroupPathRequest.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EESelectedGroup.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "EEWorldTable.h"

#include <algorithm>
#include <float.h>

const U32 kUnitClass42 = 0x42;              // moves without a speed of its own
const U32 kUnitClass5a = 0x5a;
const U32 kUnitClassb6 = 0xb6;
const U32 kUnitClass182 = 0x182;
const U32 kUnitClass1ff = 0x1ff;
const U32 kUnitClass294 = 0x294;
const S32 kPartDistance = 10;               // tiles between units that go the same way

bool EEAGIncreasingVelocityUnitSorter::FUN_005db33d(EEComplexUnit *const &left, EEComplexUnit *const &right) const
{
    bool isBefore;

    if (left->mUpgrade == right->mUpgrade)
        isBefore = left->mHitPoints < right->mHitPoints;
    else if (left->mUpgrade->GetSpeed() < right->mUpgrade->GetSpeed())
        isBefore = true;
    else
        isBefore = false;
    return isBefore;
}

EEActiveGroup::EEActiveGroup(EEPlayer *player) : EEGroup(player)
{
    mGoal = NULL;
    mUnknown6c = 5000;
    mUnknownb4 = false;
    mUnknownb5 = false;
    mUnknownb6 = false;
    FUN_005dce49();
}

EEActiveGroup::~EEActiveGroup()
{
    EEActiveGroup::FUN_005f6dfc();
    FUN_004c00c2();
    mUnknown48.clear();
    mUnknown58.clear();
}

void EEActiveGroup::FUN_005db455(EEComplexUnit *unit, bool isLeaving)
{
    EEUnitClass *unitClass = unit->mClass;

    if (unit->mHitPoints > 0 && unitClass != NULL && unitClass->mIndex != kUnitClass182) {
        if (isLeaving) {
            EEActiveGroup *group = unit->GetPlayer()->FUN_005567b9(unit);
            if (group != NULL)
                group->FUN_005f6e9e(unit);
        }
        unit->FUN_005e15a6(this);
        EEGroup::FUN_005f62fd(unit);
        FUN_005dce49();
    }
}

bool EEActiveGroup::FUN_005db4b8(std::vector<EEComplexUnit *> &units)
{
    std::vector<EEGroupPart *> parts;
    bool isAsked = false;
    GE3DPoint location;
    U2DPoint<S32> to;

    mGoal->FUN_0060aaf0(location);
    to.SetXY(UMFloor(location.GetX()), UMFloor(location.GetY()));
    if (units.size() > 0) {
        FUN_005f70a3(units, parts, kPartDistance, true);
        for (S32 i = parts.size() - 1; i >= 0; i--) {
            FUN_005f670a(parts[i]->mUnits.front()->GetTilePoint(), to, *parts[i]);
            delete parts[i];
            parts[i] = NULL;
        }
        isAsked = parts.size() != 0;
    }
    return isAsked;
}

void EEActiveGroup::FUN_005dce49()
{
    mUnknownb0 = DAT_00917bb0.GetField_0(49);
    mSpeed.mAverage = 0.0f;
    mSpeed.mHighest = 0.0f;
    mSpeed.mLowest = FLT_MAX;
    mAcceleration.mAverage = 0.0f;
    mAcceleration.mHighest = 0.0f;
    mAcceleration.mLowest = FLT_MAX;
    mMaxAngularVelocity.mAverage = 0.0f;
    mMaxAngularVelocity.mHighest = 0.0f;
    mMaxAngularVelocity.mLowest = FLT_MAX;
    mAngularAcceleration.mAverage = 0.0f;
    mAngularAcceleration.mHighest = 0.0f;
    mAngularAcceleration.mLowest = FLT_MAX;
    mPerSpeed = 0.0f;
    mPerAcceleration = 0.0f;
    mPerMaxAngularVelocity = 0.0f;
    mPerAngularAcceleration = 0.0f;
    if (FUN_0055d82a() > 0) {
        for (U32 i = 0; i < FUN_0055d82a(); i++) {
            EEUnitClassUpgrade *upgrade = FUN_0055d81b(i)->mUpgrade;
            mSpeed.mAverage += upgrade->GetSpeed();
            mAcceleration.mAverage += upgrade->GetAcceleration();
            mMaxAngularVelocity.mAverage += upgrade->GetMaxAngularVelocity();
            mAngularAcceleration.mAverage += upgrade->GetAngularAcceleration();
            if (upgrade->GetSpeed() > mSpeed.mHighest)
                mSpeed.mHighest = upgrade->GetSpeed();
            if (upgrade->GetSpeed() < mSpeed.mLowest)
                mSpeed.mLowest = upgrade->GetSpeed();
            if (upgrade->GetAcceleration() > mAcceleration.mHighest)
                mAcceleration.mHighest = upgrade->GetAcceleration();
            if (upgrade->GetAcceleration() < mAcceleration.mLowest)
                mAcceleration.mLowest = upgrade->GetAcceleration();
            if (upgrade->GetMaxAngularVelocity() > mMaxAngularVelocity.mHighest)
                mMaxAngularVelocity.mHighest = upgrade->GetMaxAngularVelocity();
            if (upgrade->GetMaxAngularVelocity() < mMaxAngularVelocity.mLowest)
                mMaxAngularVelocity.mLowest = upgrade->GetMaxAngularVelocity();
            if (upgrade->GetAngularAcceleration() > mAngularAcceleration.mHighest)
                mAngularAcceleration.mHighest = upgrade->GetAngularAcceleration();
            if (upgrade->GetAngularAcceleration() < mAngularAcceleration.mLowest)
                mAngularAcceleration.mLowest = upgrade->GetAngularAcceleration();
        }
        mSpeed.mAverage /= FUN_0055d82a();
        mAcceleration.mAverage /= FUN_0055d82a();
        mMaxAngularVelocity.mAverage /= FUN_0055d82a();
        mAngularAcceleration.mAverage /= FUN_0055d82a();
        if (mSpeed.mAverage > mSpeed.mLowest * mUnknownb0)
            mSpeed.mAverage = mSpeed.mLowest * mUnknownb0;
        if (mAcceleration.mAverage > mAcceleration.mLowest * mUnknownb0)
            mAcceleration.mAverage = mAcceleration.mLowest * mUnknownb0;
        if (mMaxAngularVelocity.mAverage > mMaxAngularVelocity.mLowest * mUnknownb0)
            mMaxAngularVelocity.mAverage = mMaxAngularVelocity.mLowest * mUnknownb0;
        if (mAngularAcceleration.mAverage > mAngularAcceleration.mLowest * mUnknownb0)
            mAngularAcceleration.mAverage = mAngularAcceleration.mLowest * mUnknownb0;
        mPerSpeed = mSpeed.mAverage > 0.0f ? 1.0f / mSpeed.mAverage : 0.0f;
        mPerAcceleration = mAcceleration.mAverage > 0.0f ? 1.0f / mAcceleration.mAverage : 0.0f;
        mPerMaxAngularVelocity = mMaxAngularVelocity.mAverage > 0.0f ? 1.0f / mMaxAngularVelocity.mAverage : 0.0f;
        mPerAngularAcceleration = mAngularAcceleration.mAverage > 0.0f ? 1.0f / mAngularAcceleration.mAverage : 0.0f;
    }
}

void EEActiveGroup::FUN_005dd18b(EESelectedGroup *source, S32 order, EEActiveGroupKind kind)
{
    U32 count = source->FUN_0055d82a();

    FUN_004c00c2();
    mUnknown48.clear();
    mUnknown58.clear();
    FUN_005f6dfc();
    mUnknown6c = 5000;
    mGoal = NULL;
    FUN_005f707b(source->mFormation);
    if (order == 0)
        source->FUN_005f95d3();
    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = source->FUN_0055d81b(i);
        if (unit->mIsValid && unit->mHitPoints > 0 && FUN_005dd2d8(unit, kind)) {
            if (unit->mActiveGroup != NULL)
                unit->mActiveGroup->FUN_005f6e9e(unit);
            unit->FUN_005e15a6(this);
            FUN_005f62fd(unit);
        }
    }
    FUN_005dce49();
    switch (order) {
    case 1:
        FUN_005dfd39(EEAGIncreasingVelocityUnitSorter());
        break;
    }
}

void EEActiveGroup::FUN_005dd27c()
{
    U32 count = FUN_0055d82a();

    for (U32 i = 0; i < count; i++) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit != NULL)
            unit->FUN_005e95d2();
    }
}

void EEActiveGroup::FUN_005dd2aa()
{
    FUN_004c00c2();
    mPlayer->mUnknown854.push_back(this);
    Reference();
    mUnknownb4 = true;
}

bool EEActiveGroup::FUN_005dd2d8(EEComplexUnit *unit, EEActiveGroupKind kind)
{
    bool isOfKind = false;

    switch (kind) {
    case kActiveAll:
        isOfKind = true;
        break;
    case kActiveInAir:
        isOfKind = (unit->mClass->mTerrain & kUnitInAir) != 0;
        break;
    case kActiveOnLand:
        isOfKind = (unit->mClass->mTerrain & kUnitOnLand) || unit->mClass->Slot54();
        break;
    case kActiveOnWater:
        isOfKind = (unit->mClass->mTerrain & kUnitOnWater) && unit->mClass->mClassType != kClassSubmergedNaval;
        break;
    case kActiveSubmerged:
        isOfKind = (unit->mClass->mTerrain & kUnitOnWater) && unit->mClass->mClassType == kClassSubmergedNaval;
        break;
    }
    return isOfKind;
}

float EEActiveGroup::FUN_005dd355(EEComplexUnit *unit)
{
    return mUnknownb6 ? mSpeed.mAverage : unit->mUpgrade->mSpeed;
}

float EEActiveGroup::FUN_005dd373(EEComplexUnit *unit)
{
    return mUnknownb6 ? mAcceleration.mAverage : unit->mUpgrade->mAcceleration;
}

float EEActiveGroup::FUN_005dd391(EEComplexUnit *unit)
{
    return mUnknownb6 ? mMaxAngularVelocity.mAverage : unit->mUpgrade->mMaxAngularVelocity;
}

float EEActiveGroup::FUN_005dd3b2(EEComplexUnit *unit)
{
    return mUnknownb6 ? mAngularAcceleration.mAverage : unit->mUpgrade->mAngularAcceleration;
}

float EEActiveGroup::FUN_005dd3d3(EEComplexUnit *unit)
{
    return mUnknownb6 ? mPerSpeed : unit->mUpgrade->mPerSpeed;
}

float EEActiveGroup::FUN_005dd3f4(EEComplexUnit *unit)
{
    return mUnknownb6 ? mPerAcceleration : unit->mUpgrade->mPerAcceleration;
}

float EEActiveGroup::FUN_005dd415(EEComplexUnit *unit)
{
    return mUnknownb6 ? mPerAngularAcceleration : unit->mUpgrade->mPerAngularAcceleration;
}

void EEActiveGroup::FUN_005dd436(EEUnitGoal *goal, bool unknownb5)
{
    mGoal = goal;
    mUnknownb5 = unknownb5;
    mUnknownb6 = goal->mKind == kGoalLocation && ((EEUGLocation *)goal)->mUseGroupMovement;
}

void EEActiveGroup::FUN_005f6dfc()
{
    U32 count = FUN_0055d82a();

    for (U32 i = 0; i < count; i++)
        FUN_0055d81b(i)->ClearActiveGroup();
    EEGroup::FUN_005f6dfc();
    FUN_005dce49();
}

void EEActiveGroup::FUN_005de44a()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit->mUnknown335 && unit->mHitPoints > 0 && !unit->mClass->GetIsCitizen())
            i++;
        else
            FUN_005f6e9e(unit);
    }
}

void EEActiveGroup::FUN_005de49c()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        U32 index = unit->mClass->mIndex;
        if (unit->mUnknown335 && unit->mHitPoints > 0 && unit->mUnknown340
            && (unit->mUpgrade->mAttack != 0.0f || unit->mClass->mField_344 != 0 || index == kUnitClassb6
                || index == kUnitClass294 || index == kUnitClass1ff || index == kUnitClass5a
                || unit->mClass->GetIsPriest()))
            i++;
        else
            FUN_005f6e9e(unit);
    }
}

void EEActiveGroup::FUN_005de7cb()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (!unit->mClass->mField_3af)
            FUN_005f6e9e(unit);
        else
            i++;
    }
}

void EEActiveGroup::FUN_005de807()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit->mUnknown335 && unit->mHitPoints > 0 && unit->mClass->GetIsCitizen())
            i++;
        else
            FUN_005f6e9e(unit);
    }
}

void EEActiveGroup::FUN_005dee09()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        EEComplexUnit *unit = FUN_0055d81b(i);
        if (unit->mUnknown335 && unit->mHitPoints > 0
            && (unit->mUpgrade->mSpeed != 0.0f || unit->mClass->mIndex == kUnitClass42))
            i++;
        else
            FUN_005f6e9e(unit);
    }
}

void EEActiveGroup::FUN_005f6e9e(EEComplexUnit *unit)
{
    EEGroup::FUN_005f6e9e(unit);
    unit->ClearActiveGroup();
    mLocations.erase(unit->GetUnitID());
    FUN_005dce49();
    if (mRequests.size() > 0) {
        EEGroupPathRequest *request = FUN_005f6627(unit);
        if (request != NULL) {
            request->FUN_005e14bf(unit->mUnitID);
            if (request->mUnits.size() == 0)
                FUN_005f6e52(request->mRequest->mID);
        }
    }
}

bool EEActiveGroup::FUN_005df185(const GE3DPoint &location)
{
    std::map<U32, GE3DPoint>::iterator i;
    bool isTaken = false;

    for (i = mLocations.begin(); i != mLocations.end(); ++i) {
        if (i->second == location) {
            isTaken = true;
            break;
        }
        RTSUnit *unit = EEWorld::DAT_00918300.FUN_0053b889(i->first);
        if (unit != NULL) {
            EEUnitClass *unitClass = ((EEComplexUnit *)unit)->mClass;
            if (location.DistanceToSquared(i->second)
                < (float)(unitClass->GetInnerCollisionSphere() * 0.5f) * (float)(unitClass->GetInnerCollisionSphere() * 0.5f))
                isTaken = true;
        }
    }
    return isTaken;
}

bool EEActiveGroup::FUN_005df23d(const GE3DPoint &location)
{
    std::map<U32, GE3DPoint>::iterator i;
    bool isTaken = false;

    for (i = mLocations.begin(); i != mLocations.end(); ++i) {
        if (i->second == location) {
            isTaken = true;
            break;
        }
        GE2DPoint at = i->second.Get2DPoint();
        U2DPoint<S32> tile;
        tile.SetXY((S32)at.GetX(), (S32)at.GetY());
        GE2DPoint to = location.Get2DPoint();
        U2DPoint<S32> toTile;
        toTile.SetXY((S32)to.GetX(), (S32)to.GetY());
        U2DPoint<S32> region = EEWorld::DAT_00918300.GetMap()->mUnitRegions->GetRegion(tile.GetX(), tile.GetY());
        U2DPoint<S32> toRegion;
        toRegion.SetXY(toTile.GetX() / EEWorld::DAT_00918300.GetMap()->mUnitRegions->mTilesPerRegion,
                       toTile.GetY() / EEWorld::DAT_00918300.GetMap()->mUnitRegions->mTilesPerRegion);
        if (toRegion.GetX() == region.GetX() && toRegion.GetY() == region.GetY())
            isTaken = true;
    }
    return isTaken;
}

void EEActiveGroup::FUN_005df33d(EEComplexUnit *unit, const GE3DPoint &location)
{
    mLocations[unit->GetUnitID()] = location;
}

void EEActiveGroup::FUN_005f912f()
{
    U32 i = 0;

    while (i < FUN_0055d82a()) {
        if (FUN_0055d81b(i)->mIsValid && FUN_0055d81b(i)->mHitPoints > 0)
            i++;
        else
            FUN_005f6e9e(FUN_0055d81b(i));
    }
    if (mRequests.size() > 0)
        FUN_005f7699();
    else if (FUN_0055d82a() == 0)
        FUN_005dd2aa();
}

void EEActiveGroup::FUN_005dfd39(EEAGIncreasingVelocityUnitSorter sorter)
{
    std::sort(mUnits.begin(), mUnits.end(), sorter);
}

void EEActiveGroup::FUN_005f62fd(EEComplexUnit *unit)
{
    FUN_005db455(unit, false);
}
