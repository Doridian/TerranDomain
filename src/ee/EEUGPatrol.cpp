#include "EEUGPatrol.h"

#include "../common/Fixes.h"
#include "../lle/FSFile.h"
#include "../lle/UWideString.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEWorld.h"

const UString EEUGPatrol::sDataStringID("EEUGPatrol-Data");

EEUGPatrol::EEUGPatrol(bool unknown1c) : EEUnitGoal(kGoalPatrol, unknown1c)
{
    mPatrolGroup = new EEPPatrolGroup;
    mCurrentPatrolPoint = NULL;
    mGoingForward = true;
}

EEUGPatrol::EEUGPatrol(EEPPatrolGroup *group, EEComplexUnit *point, bool unknown1c) : EEUnitGoal(kGoalPatrol, unknown1c)
{
    mPatrolGroup = group;
    if (mPatrolGroup != NULL)
        mPatrolGroup->Reference();
    mCurrentPatrolPoint = point;
    if (mCurrentPatrolPoint != NULL)
        mCurrentPatrolPoint->Reference();
    mGoingForward = true;
}

EEUGPatrol::~EEUGPatrol()
{
    if (mPatrolGroup != NULL)
        mPatrolGroup->Dereference();
    if (mCurrentPatrolPoint != NULL)
        mCurrentPatrolPoint->FUN_004fcad3();
}

void EEUGPatrol::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGPatrol - Patrol Group ID is %d\n", mPatrolGroup->mID);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGPatrol - Current Patrol Point #%08x\n",
            mCurrentPatrolPoint != NULL ? mCurrentPatrolPoint->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGPatrol - Going Forward Flag is %d\n", mGoingForward == true);
    EEUnitGoal::DumpOOSInformation(file);
}

S32 EEUGPatrol::FUN_0060aa2a()
{
    S32 sum = mPatrolGroup->mID;
    sum += (mCurrentPatrolPoint != NULL ? mCurrentPatrolPoint->mUnitID : 0) + (mGoingForward == true);
    return sum + EEUnitGoal::FUN_0060aa2a();
}

EEUnitGoal *EEUGPatrol::FUN_0060a9cf()
{
    EEUGPatrol *copy;
    if (mPatrolGroup != NULL)
        copy = new EEUGPatrol(mPatrolGroup, mPatrolGroup->FUN_00552879(mCurrentPatrolPoint), GetUnknown1c());
    else
        copy = new EEUGPatrol(mPatrolGroup, NULL, GetUnknown1c());
    return copy;
}

void EEUGPatrol::FUN_0060aa52(UWideString &text)
{
    UWideString line;
    if (mPatrolGroup != NULL)
        sprintf(line, "pat %d:", mPatrolGroup->FUN_006159be());
    else
        sprintf(line, "pat 0:");
    text += line;
}

void EEUGPatrol::FUN_0060aaa1(UWideString &text)
{
    UWideString line;
    sprintf(line, "Patrol\nPatrol Points: %d", mPatrolGroup != NULL ? mPatrolGroup->FUN_006159be() : 0);
    text += line;
    if (mPatrolGroup != NULL) {
        sprintf(line, "Patrol Points: ( ");
        text += line;
        EEComplexUnit *last = mPatrolGroup->FUN_0055d8ca();
        if (last != NULL) {
            EEComplexUnit *point = mPatrolGroup->FUN_0055274c(last);
            while (point != NULL && point != last) {
                sprintf(line, "{%d,%d} ", point->mTileX, point->mTileY);
                text += line;
                point = mPatrolGroup->FUN_0055274c(point);
            }
            sprintf(line, " )\n");
            text += line;
        }
    }
}

void EEUGPatrol::FUN_0060aaf0(GE3DPoint &location)
{
#ifdef PORT
    if (mCurrentPatrolPoint == NULL && IsFixed(kFixRallyPointOnFirstPatrolFlag)) {
        EEComplexUnit *first = mPatrolGroup != NULL ? mPatrolGroup->FUN_0055274c(NULL) : NULL;
        if (first != NULL)
            first->FUN_00616b0c(location);
        return;
    }
#endif
    mCurrentPatrolPoint->FUN_00616b0c(location);
}

void EEUGPatrol::FUN_0060ab08(EEComplexUnit *unit)
{
    if (unit->GetState() == kStateGetNextPatrolPoint) {
        // the only flag, and it's there
        if (mCurrentPatrolPoint != NULL && mPatrolGroup->FUN_006159be() == 1 &&
            unit->mTileX == mCurrentPatrolPoint->mTileX && unit->mTileY == mCurrentPatrolPoint->mTileY)
            return;
        if (mPatrolGroup != NULL) {
            EEComplexUnit *point;
            if (mGoingForward) {
                point = mPatrolGroup->FUN_0055274c(mCurrentPatrolPoint);
                if (point == NULL) {
                    point = mPatrolGroup->FUN_00552879(mCurrentPatrolPoint);
                    mGoingForward = false;
                }
            } else {
                point = mPatrolGroup->FUN_00552879(mCurrentPatrolPoint);
                if (point == NULL) {
                    point = mPatrolGroup->FUN_0055274c(mCurrentPatrolPoint);
                    mGoingForward = true;
                }
            }
            if (point != NULL) {
                if (mCurrentPatrolPoint != NULL)
                    mCurrentPatrolPoint->FUN_004fcad3();
                mCurrentPatrolPoint = point;
                mCurrentPatrolPoint->Reference();
                FUN_004c2085(0);
                unit->FUN_005efcf0(kStatePrepareToMove);
                unit->mClass->FUN_0061ad41(unit);
            }
        }
    }
}

S32 EEUGPatrol::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    U32 id;

    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK) {
        result = file.Read(id);
        if (result == keseOK) {
            FUN_0055d8e5(NULL);
            mPatrolGroup = (EEPPatrolGroup *)id;
            result = file.Read(id);
            if (result == keseOK) {
                mCurrentPatrolPoint = (EEComplexUnit *)id;
                result = file.Read(mGoingForward);
            }
        }
    }
    return result;
}

S32 EEUGPatrol::FUN_0060b3ee(U32 major, U32 minor)
{
    S32 result = keseOK;

    if ((S32)mCurrentPatrolPoint != -1) {
        mCurrentPatrolPoint = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)mCurrentPatrolPoint));
        if (mCurrentPatrolPoint != NULL)
            mCurrentPatrolPoint->Reference();
        else
            result = 3;
    } else {
        mCurrentPatrolPoint = NULL;
        result = 3;
    }
    if (result == keseOK && (S32)mPatrolGroup != -1) {
        mPatrolGroup = mCurrentPatrolPoint->GetPlayer()->FUN_00556dcf((U32)mPatrolGroup);
        if (mPatrolGroup != NULL) {
            mPatrolGroup->Reference();
        } else {
            result = 3;
            mPatrolGroup = NULL;
        }
    } else {
        mPatrolGroup = NULL;
    }
    return result;
}

void EEUGPatrol::FUN_00628690(EEComplexUnit *unit)
{
    if (mCurrentPatrolPoint != NULL) {
        mCurrentPatrolPoint->FUN_004fcad3();
        mCurrentPatrolPoint = NULL;
    }
    EEComplexUnit *point = mPatrolGroup->FUN_005526e3(unit->GetTileX(), unit->GetTileY());
    if (point != NULL) {
        mCurrentPatrolPoint = point;
        mCurrentPatrolPoint->Reference();
        unit->FUN_005efcf0(kStatePrepareToMove);
        unit->mClass->FUN_0061ad41(unit);
    }
}

S32 EEUGPatrol::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK) {
        U32 groupID;
        if (mPatrolGroup != NULL && mPatrolGroup->FUN_006159be() != 0)
            groupID = mPatrolGroup->mID;
        else
            groupID = -1;
        result = file.Write(groupID);
        if (result == keseOK) {
            U32 pointID;
            if (mCurrentPatrolPoint != NULL && mCurrentPatrolPoint->mIsValid)
                pointID = mCurrentPatrolPoint->mUnitID;
            else
                pointID = -1;
            result = file.Write(pointID);
            if (result == keseOK)
                result = file.Write(mGoingForward);
        }
    }
    return result;
}

bool EEUGPatrol::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    return EEUnitGoal::FUN_0062871e(unit, trigger);
}

S32 EEUGPatrol::FUN_004c2099()
{
    return kStateGetNextPatrolPoint;
}
