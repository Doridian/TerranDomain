#include "EEUnitGoal.h"

#include "../lle/FSFile.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUGBuildRepair.h"
#include "EEUGCastCalamity.h"
#include "EEUGExplore.h"
#include "EEUGGather.h"
#include "EEUGHealUnit.h"
#include "EEUGLoadGarrison.h"
#include "EEUGLoadTransport.h"
#include "EEUGLocation.h"
#include "EEUGPatrol.h"
#include "EEUGUnloadTransport.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"
#include "RTSPhysics.h"

const UString EEUnitGoal::sDataStringID("EEUnitGoal-Data");
U32 EEUnitGoal::DAT_009424d8 = 0;

EEUnitGoal::EEUnitGoal(unsigned char kind, bool unknown1c)
    : mKind(kind), mUnknown1c(unknown1c)
{
    mUnknown8 = 5000;
    mUnknown1d = false;
    mUnknown4 = true;
    mUnknownc = 0;
    mUnknown10 = gPhysicsThread->mTime;
    mUnknown14 = ++DAT_009424d8;
    mUnknown18 = 0;
}

void EEUnitGoal::FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location)
{
    FUN_0060aaf0(location);
    if (unit->mActiveGroup != NULL)
        unit->mActiveGroup->FUN_005df33d(unit, location);
}

void EEUnitGoal::DumpOOSInformation(FILE *file)
{
}

S32 EEUnitGoal::FUN_0060aa2a()
{
    return 0;
}

EEUnitGoal *EEUnitGoal::FUN_0062841c(unsigned char kind)
{
    EEUnitGoal *goal = NULL;
    switch (kind) {
    case kGoalAttackGround:
        goal = new EEUGAttackGround(false);
        break;
    case kGoalAttackUnit:
        goal = new EEUGAttackUnit(false);
        break;
    case kGoalBuildRepair:
        goal = new EEUGBuildRepair(false);
        break;
    case kGoalCastCalamity:
        goal = new EEUGCastCalamity(false);
        break;
    case kGoalExplore:
        goal = new EEUGExplore(false);
        break;
    case kGoalGather:
        goal = new EEUGGather(false);
        break;
    case kGoalLoadGarrison:
        goal = new EEUGLoadGarrison(false);
        break;
    case kGoalLoadTransport:
        goal = new EEUGLoadTransport(false);
        break;
    case kGoalLocation:
        goal = new EEUGLocation(false, false, false, 0);
        break;
    case kGoalPatrol:
        goal = new EEUGPatrol(false);
        break;
    case kGoalUnloadTransport:
        goal = new EEUGUnloadTransport(false);
        break;
    case kGoalHealUnit:
        goal = new EEUGHealUnit(false);
        break;
    }
    if (goal != NULL)
        goal->mUnknown14 = --DAT_009424d8;
    return goal;
}

S32 EEUnitGoal::FUN_006285bf()
{
    return 3;
}

S32 EEUnitGoal::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    S32 result = file.Read(mUnknown8);
    if (major > 0 || minor > 14) {
        if (!(major > 0 || minor >= 135)) {
            if (result == keseOK)
                result = file.Read(mUnknown1c);
            if (minor >= 100 && result == keseOK)
                result = file.Read(mUnknown14);
            else
                mUnknown14 = 0;
        } else {
            if (result == keseOK)
                result = file.Read(mUnknown1c);
            if (minor >= 100 && result == keseOK)
                result = file.Read(mUnknown14);
            else
                mUnknown14 = 0;
            if (result == keseOK)
                result = file.Read(mUnknown1d);
            if (result == keseOK && (major > 0 || minor >= 157))
                result = file.Read(mUnknownc);
            if (result == keseOK && (major > 0 || minor >= 164))
                result = file.Read(mUnknown10);
        }
    }
    return result;
}

void EEUnitGoal::FUN_00628690(EEComplexUnit *unit)
{
    unit->FUN_005efcf0(FUN_004c2099());
    unit->mClass->FUN_0061ad41(unit);
}

S32 EEUnitGoal::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = file.Write(mUnknown8);
    if (result == keseOK)
        result = file.Write(mUnknown1c);
    if (result == keseOK)
        result = file.Write(mUnknown14);
    if (result == keseOK)
        result = file.Write(mUnknown1d);
    if (result == keseOK)
        result = file.Write(mUnknownc);
    if (result == keseOK)
        result = file.Write(mUnknown10);
    return result;
}

bool EEUnitGoal::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    if (trigger == kTriggerUnitFacingNotRequired)
        return true;
    return false;
}
