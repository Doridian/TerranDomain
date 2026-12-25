#include "EEUGLocation.h"

#include "../lle/FSFile.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "../lle/UWideString.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"

const UString EEUGLocation::sDataStringID("EEUGLocation-Data");

const float kFacingTolerance = 0.017453292f;    // a degree

EEUGLocation::EEUGLocation(float x, float y, float z, bool unknown1c, bool isForcedMove, bool shouldFace, float yaw,
                           bool isAutoWaypoint, unsigned char groupPathState)
    : EEUnitGoal(kGoalLocation, unknown1c)
{
    mLocation.SetX(x);
    mLocation.SetY(y);
    mLocation.SetZ(z);
    mIsForcedMove = isForcedMove;
    mUseGroupMovement = false;
    mShouldFace = shouldFace;
    mYaw = yaw;
    mIsAutoWaypoint = isAutoWaypoint;
    mGroupPathState = groupPathState;
}

EEUGLocation::EEUGLocation(const GE2DPoint &location, bool unknown1c, bool isForcedMove, bool shouldFace, float yaw,
                           bool isAutoWaypoint, unsigned char groupPathState)
    : EEUnitGoal(kGoalLocation, unknown1c)
{
    mLocation.SetX(location.GetX());
    mLocation.SetY(location.GetY());
    mLocation.SetZ(0.0f);
    mIsForcedMove = isForcedMove;
    mUseGroupMovement = false;
    mShouldFace = shouldFace;
    mYaw = yaw;
    mIsAutoWaypoint = isAutoWaypoint;
    mGroupPathState = groupPathState;
}

EEUGLocation::EEUGLocation(const GE3DPoint &location, bool unknown1c, bool isForcedMove, bool shouldFace, float yaw,
                           bool isAutoWaypoint, unsigned char groupPathState)
    : EEUnitGoal(kGoalLocation, unknown1c)
{
    mLocation = location;
    mIsForcedMove = isForcedMove;
    mUseGroupMovement = false;
    mShouldFace = shouldFace;
    mYaw = yaw;
    mIsAutoWaypoint = isAutoWaypoint;
    mGroupPathState = groupPathState;
}

EEUGLocation::EEUGLocation(bool unknown1c, bool isForcedMove, bool isAutoWaypoint, unsigned char groupPathState)
    : EEUnitGoal(kGoalLocation, unknown1c), mYaw(0.0f), mIsForcedMove(isForcedMove), mShouldFace(false),
      mIsAutoWaypoint(isAutoWaypoint), mUseGroupMovement(false), mGroupPathState(groupPathState)
{
}

EEUnitGoal *EEUGLocation::FUN_0060a9cf()
{
    EEUGLocation *copy = new EEUGLocation(mLocation, GetUnknown1c(), mIsForcedMove, mShouldFace, mYaw, mIsAutoWaypoint,
                                          mGroupPathState);
    copy->mUseGroupMovement = mUseGroupMovement;
    return copy;
}

void EEUGLocation::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLocation - Location is (%6.6f, %6.6f, %6.6f)\n", mLocation.GetX(),
            mLocation.GetY(), mLocation.GetZ());
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLocation - Yaw is %6.6f\n", mYaw);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLocation - Forced Move Flag is %d\n", mIsForcedMove == true);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLocation - Should Face Flag is %d\n", mShouldFace == true);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLocation - Is Auto Waypoint Flag is %d\n", mIsAutoWaypoint == true);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLocation - Use Group Movement Flag is %d\n", mUseGroupMovement == true);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGLocation - Group Path State is %d\n", mGroupPathState);
    EEUnitGoal::DumpOOSInformation(file);
}

S32 EEUGLocation::FUN_0060aa2a()
{
    float value;
    S32 sum;

    value = mLocation.GetX();
    sum = *(S32 *)&value;
    value = mLocation.GetY();
    sum += *(S32 *)&value;
    value = mLocation.GetZ();
    sum += *(S32 *)&value;
    value = mYaw;
    sum += *(S32 *)&value + (mIsForcedMove == true) + (mShouldFace == true) + (mIsAutoWaypoint == true) +
           (mUseGroupMovement == true) + mGroupPathState;
    return sum + EEUnitGoal::FUN_0060aa2a();
}

bool EEUGLocation::FUN_00614f52(EEComplexUnit *unit)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector facing;
    unit->mModel.GetLocation().Apply(ahead, facing);
    float yaw = UMArcTan2(-facing.GetX(), facing.GetY());
    float turn = yaw - GetYaw();
    if (turn < -3.1415927f)
        turn += 6.2831855f;
    else if (turn > 3.1415927f)
        turn -= 6.2831855f;
    bool isFacing = turn >= -kFacingTolerance && turn <= kFacingTolerance;
    if (isFacing) {
        GETransformation location;
        location = unit->mModel.GetLocation();
        location.SetOrientationYPR(mYaw, 0.0f, 0.0f);
        unit->FUN_005f043b(location, true);
    }
    return isFacing;
}

void EEUGLocation::FUN_0060aa52(UWideString &text)
{
    UWideString line;

    sprintf(line, "loc %.2f,%.2f,%.2f: auto(%d)", mLocation.GetX(), mLocation.GetY(), mLocation.GetZ(),
            mIsAutoWaypoint);
    text += line;
}

void EEUGLocation::FUN_0060aaa1(UWideString &text)
{
    UWideString line;

    sprintf(line, "Location: %.2f,%.2f,%.2f\nAutoWaypoint:%s\nYaw:%.4f\nAttackMove:%s\nShouldFace:%s\n",
            mLocation.GetX(), mLocation.GetY(), mLocation.GetZ(), mIsAutoWaypoint ? "true" : "false", mYaw,
            mIsForcedMove ? "false" : "true", mShouldFace ? "true" : "false");
    text += line;
}

void EEUGLocation::FUN_0060aaf0(GE3DPoint &location)
{
    location = mLocation;
}

S32 EEUGLocation::FUN_004c2099()
{
    return kStatePrepareToMove;
}

S32 EEUGLocation::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (major <= 0 && minor <= 14) {
        if (result == keseOK)
            result = mLocation.Load(file);
    } else if (major <= 0 && minor <= 25) {
        if (result == keseOK)
            result = mLocation.Load(file);
        if (result == keseOK)
            result = file.Read(mIsForcedMove);
    } else if (major <= 0 && minor < 135) {
        if (result == keseOK)
            result = mLocation.Load(file);
        if (result == keseOK)
            result = file.Read(mIsForcedMove);
        if (result == keseOK)
            result = file.Read(mYaw);
        if (result == keseOK)
            result = file.Read(mShouldFace);
    } else if (major <= 0 && minor < 173) {
        if (result == keseOK)
            result = mLocation.Load(file);
        if (result == keseOK)
            result = file.Read(mIsForcedMove);
        if (result == keseOK)
            result = file.Read(mYaw);
        if (result == keseOK)
            result = file.Read(mShouldFace);
        if (result == keseOK)
            result = file.Read(mIsAutoWaypoint);
    } else {
        if (result == keseOK)
            result = mLocation.Load(file);
        if (result == keseOK)
            result = file.Read(mIsForcedMove);
        if (result == keseOK)
            result = file.Read(mYaw);
        if (result == keseOK)
            result = file.Read(mShouldFace);
        if (result == keseOK)
            result = file.Read(mIsAutoWaypoint);
        if (result == keseOK)
            result = file.Read(mUseGroupMovement);
    }
    return result;
}

void EEUGLocation::FUN_00628690(EEComplexUnit *unit)
{
    if (unit->mClass->mClassType != kClassAirplane) {
        GE3DPoint location = unit->mModel.GetLocation().GetPosition();
        if (location == mLocation) {
            if (mShouldFace)
                unit->FUN_005efcf0(kStateTurnToUnitFacing);
            else
                unit->FUN_005efcf0(kStateIdle);
        } else {
            if (!mIsForcedMove && unit->mUnknown2ac != 0)
                unit->mUnknown2ac = 0;
            unit->FUN_005efcf0(kStatePrepareToMove);
        }
    } else {
        unit->FUN_005efcf0(kStatePrepareToMove);
    }
    unit->mClass->FUN_0061ad41(unit);
}

S32 EEUGLocation::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK)
        result = mLocation.Save(file);
    if (result == keseOK)
        result = file.Write(mIsForcedMove);
    if (result == keseOK)
        result = file.Write(mYaw);
    if (result == keseOK)
        result = file.Write(mShouldFace);
    if (result == keseOK)
        result = file.Write(mIsAutoWaypoint);
    if (result == keseOK)
        result = file.Write(mUseGroupMovement);
    return result;
}

bool EEUGLocation::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    bool isDone;

    switch (trigger) {
    case kTriggerUnitFacingNotRequired:
        isDone = false;
        if (!mShouldFace || unit->mGoalQueues[0].mGoals.size() > 1)
            isDone = true;
        return isDone;
    case kTriggerCompletedUnitFacing:
        return FUN_00614f52(unit);
    default:
        return EEUnitGoal::FUN_0062871e(unit, trigger);
    }
}
