#include "EEUGCastCalamity.h"

#include "../lle/FSFile.h"
#include "../lle/UMath.h"
#include "../lle/UWideString.h"
#include "EEActiveGroup.h"
#include "EECalamityManager.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EETechTree.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitSet.h"
#ifdef PORT
#include "UnitFunctions.h"
#endif
#include "EEWorld.h"
#ifdef PORT
#include "../aoc/Calamities.h"
#endif

const UString EEUGCastCalamity::sDataStringID("EEUGCastCalamity-Data");

EEUGCastCalamity::EEUGCastCalamity(EEComplexUnit *source, EEUnit *target, S32 x, S32 y, S32 calamity, bool unknown1c)
    : EEUnitGoal(kGoalCastCalamity, unknown1c)
{
    mSourceUnit = source;
    if (mSourceUnit != NULL)
        mSourceUnit->Reference();
    mTargetUnit = target;
    if (mTargetUnit != NULL)
        mTargetUnit->Reference();
    mTileX = x;
    mTileY = y;
    mCalamityType = calamity;
}

EEUGCastCalamity::EEUGCastCalamity(bool unknown1c) : EEUnitGoal(kGoalCastCalamity, unknown1c)
{
    mSourceUnit = NULL;
    mTargetUnit = NULL;
    mTileX = kOffTheMap;
    mTileY = kOffTheMap;
    mCalamityType = 100000;
}

EEUGCastCalamity::~EEUGCastCalamity()
{
    if (mSourceUnit != NULL)
        mSourceUnit->FUN_004fcad3();
    if (mTargetUnit != NULL)
        mTargetUnit->FUN_004fcad3();
}

void EEUGCastCalamity::FUN_0060e3c1(EEComplexUnit *unit)
{
    EETechTreeNode *node = unit->GetPlayer()->mTechTree->FUN_004019a1(mCalamityType);
    if (node != NULL) {
        EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
        if (calamity != NULL)
            calamity->Slot30(unit, mTileX, mTileY);
    }
}

void EEUGCastCalamity::FUN_0060e411(EEComplexUnit *unit)
{
    bool isCast = false;

    unit->SetPhysicsAction(6);
    unit->FUN_005e9770();
    EEPlayer *player = unit->GetPlayer();
    EETechTreeNode *node = player->mTechTree->FUN_004019a1(mCalamityType);
    if (node != NULL) {
        EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
        if (calamity != NULL) {
            switch (calamity->Slot14()) {
            case 1:
                isCast = EECalamityManager::Instance()->FUN_004a8df4(
                    node->GetField_cc(), mSourceUnit->GetUnitID(), player->GetPlayerNumber());
                break;
            case 2:
                isCast = EECalamityManager::Instance()->FUN_004a8e46(
                    node->GetField_cc(), mSourceUnit->GetUnitID(), mTileX, mTileY, player->GetPlayerNumber());
                break;
            case 3:
                isCast = EECalamityManager::Instance()->FUN_004a8f05(node->GetField_cc(), mSourceUnit->GetUnitID(),
                                                                         mTargetUnit->GetUnitID(),
                                                                         player->GetPlayerNumber());
                break;
            }
            mSourceUnit->GetPlayer()->mStatistics.FUN_0055dbcf(6, 1);
            if (isCast) {
                S32 power = unit->mPower;
                power -= calamity->FUN_004a8a22();
                unit->SetPower(power);
            }
        }
    }
}

void EEUGCastCalamity::FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location)
{
    FUN_0060e605(location);
    if (unit->mActiveGroup != NULL)
        unit->mActiveGroup->FUN_005df33d(unit, location);
}

void EEUGCastCalamity::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGCastCalamity Source Unit ID #%08x\n",
            mSourceUnit != NULL ? mSourceUnit->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGCastCalamity Target Unit ID #%08x\n",
            mTargetUnit != NULL ? mTargetUnit->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGCastCalamity Tile X: %d\n", mTileX);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGCastCalamity Tile Y: %d\n", mTileY);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGCastCalamity Calamity Type: %d\n", mCalamityType);
}

S32 EEUGCastCalamity::FUN_0060aa2a()
{
    S32 sum = 0;
    sum += mSourceUnit != NULL ? mSourceUnit->mUnitID : 0;
    sum += (mTargetUnit != NULL ? mTargetUnit->mUnitID : 0) + mTileX + mTileY + mCalamityType;
    return sum + EEUnitGoal::FUN_0060aa2a();
}

void EEUGCastCalamity::FUN_0060e605(GE3DPoint &location)
{
    if (mTargetUnit != NULL)
        mTargetUnit->FUN_00616b0c(location);
    else if (mCalamityType == 1916)
        mSourceUnit->FUN_00616b0c(location);
    else
        EEWorld::DAT_00918300.GetMap()->FUN_0051200b(mTileX, mTileY, location);
    if (mSourceUnit->GetCruiseAltitude() > 0.0f)
        location.SetZ(mSourceUnit->GetCruiseAltitude());
}

EEUnitGoal *EEUGCastCalamity::FUN_0060a9cf()
{
    return new EEUGCastCalamity(mSourceUnit, mTargetUnit, mTileX, mTileY, mCalamityType, GetUnknown1c());
}

void EEUGCastCalamity::FUN_0060aa52(UWideString &text)
{
    UWideString line;
    sprintf(line, "cc: %d,%d,%d,%d,%d", mSourceUnit->mUnitID, mTargetUnit != NULL ? mTargetUnit->mUnitID : -1, mTileX,
            mTileY, mCalamityType);
    text += line;
}

void EEUGCastCalamity::FUN_0060aaa1(UWideString &text)
{
    UWideString line;
    text += "Casting Calamity";
    if (mTargetUnit != NULL) {
        sprintf(line, "Cast On Unit: %s\n", (const char *)mTargetUnit->mClass->mName);
        text += line;
    }
    // two values more than it has places for
    sprintf(line, "Calamity Location/Type: (%d,%d) - Type:%d", mSourceUnit->mUnitID,
            mTargetUnit != NULL ? mTargetUnit->mUnitID : -1, mTileX, mTileY, mCalamityType);
    text += line;
}

bool EEUGCastCalamity::FUN_0060e793(EEComplexUnit *unit)
{
    GE3DPoint location;
    bool result = false;

    EETechTreeNode *node = unit->GetPlayer()->mTechTree->FUN_004019a1(mCalamityType);
    if (node != NULL) {
        EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
        if (calamity != NULL)
            result = calamity->EECalamityClass::FUN_004a8952(unit, location, mTileX, mTileY, true, NULL) == 0;
    }
    return result;
}

void EEUGCastCalamity::FUN_0060aaf0(GE3DPoint &location)
{
    if (mTargetUnit != NULL)
        mTargetUnit->FUN_00616b0c(location);
    else
        EEWorld::DAT_00918300.GetMap()->FUN_0051200b(mTileX, mTileY, location);
}

void EEUGCastCalamity::FUN_0060ab08(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateFaceEnemyUnit:
        unit->SetPhysicsAction(1);
        unit->FUN_005efd6d(13, -1, false);
        unit->FUN_005e9770();
        break;
    case kStateCastCalamity:
        unit->SetPhysicsAction(1);
        unit->FUN_005efd6d(11, -1, false);
        FUN_0060e411(unit);
        break;
    case kStateCalamityPreCast:
        FUN_0060e3c1(unit);
        break;
    }
}

void EEUGCastCalamity::FUN_0060b380(EEComplexUnit *unit)
{
    if (mSourceUnit != NULL)
        mSourceUnit->FUN_004fcad3();
    mSourceUnit = unit;
    if (mSourceUnit != NULL)
        mSourceUnit->Reference();
}

S32 EEUGCastCalamity::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    U32 id = -1;
    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK) {
        result = file.Read(id);
        if (result == keseOK) {
            mSourceUnit = (EEComplexUnit *)id;
            result = file.Read(id);
            if (result == keseOK) {
                mTargetUnit = (EEUnit *)id;
                result = file.Read(mTileX);
                if (result == keseOK) {
                    result = file.Read(mTileY);
                    if (result == keseOK)
                        result = file.Read(mCalamityType);
                }
            }
        }
    }
    return result;
}

S32 EEUGCastCalamity::FUN_0060b3ee(U32 major, U32 minor)
{
    S32 result = 3;

    if ((S32)mSourceUnit != -1) {
        mSourceUnit = dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)mSourceUnit));
        if (mSourceUnit != NULL) {
            mSourceUnit->Reference();
            result = keseOK;
            if ((S32)mTargetUnit != -1) {
                mTargetUnit = EEWorld::DAT_00918300.GetUnit((U32)mTargetUnit);
                if (mTargetUnit != NULL)
                    mTargetUnit->Reference();
            } else {
                mTargetUnit = NULL;
            }
        } else {
            mTargetUnit = NULL;
        }
    } else {
        mSourceUnit = NULL;
        mTargetUnit = NULL;
    }
    return result;
}

S32 EEUGCastCalamity::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK) {
        U32 sourceID = mSourceUnit != NULL ? mSourceUnit->mUnitID : -1;
        U32 id = sourceID;
        result = file.Write(id);
        if (result == keseOK) {
            U32 targetID = mTargetUnit != NULL ? mTargetUnit->mUnitID : -1;
            id = targetID;
            result = file.Write(id);
            if (result == keseOK) {
                result = file.Write(mTileX);
                if (result == keseOK) {
                    result = file.Write(mTileY);
                    if (result == keseOK)
                        result = file.Write(mCalamityType);
                }
            }
        }
    }
    return result;
}

bool EEUGCastCalamity::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    GE3DPoint from;
    GE3DPoint location;
    U32 range = 1000;
    bool result;

    switch (trigger) {
    case kTriggerEnemyUnitDestroyed:
        if (mTargetUnit != NULL && (mTargetUnit->mHitPoints == 0 || mTargetUnit->mTileX == kOffTheMap))
            result = true;
        else
            result = false;
        break;
    case kTriggerUnitInWeaponRange: {
        EETechTreeNode *node = unit->GetPlayer()->mTechTree->FUN_004019a1(mCalamityType);
        if (node != NULL) {
            EECalamityClass *calamity = EECalamityManager::Instance()->FUN_004a8fb7(node->GetField_cc());
            if (calamity != NULL) {
                EEUnitSet *set = DAT_00917570.FUN_0040dd73(145);
                if (set != NULL && set->FUN_0052bfa4(unit->mClass->mIndex))
                    range = calamity->mRange + URound(unit->mUpgrade->mRange);
#ifdef PORT
                else if (IsConquest() && node->GetField_cc() == kFlamingArrowsCalamity)
                    range = URound(unit->mUpgrade->mRange);
#endif
                else
                    range = calamity->mRange;
            }
        }
#ifdef PORT
        if (IsConquest() && mTargetUnit != NULL && range == 0) {        // it goes up to it
            mTargetUnit->FUN_00616b0c(location);
            unit->FUN_00616b0c(from);
            return FUN_00631935(unit, mTargetUnit, location.DistanceToSquared(from));
        }
#endif
        if (mTargetUnit != NULL) {
            if (unit->FUN_00489d06(mTargetUnit) <= (KEPT)(range * range))
                result = true;
            else
                result = false;
        } else {
            unit->FUN_00616b0c(from);
            FUN_0060e605(location);
            if (from.DistanceToSquared(location) <= (KEPT)(range * range))
                result = true;
            else
                result = false;
        }
        break;
    }
    case kTriggerFacingEnemyUnit:
        if (mTargetUnit != NULL) {
            result = unit->GetClass()->FUN_0061fc51(unit, mTargetUnit, false);
        } else {
            FUN_0060aaf0(location);
            result = unit->GetClass()->FUN_0061fcaf(unit, location, false);
        }
        break;
    case kTriggerUnitFacingNotRequired:
        result = true;
        break;
#ifdef PORT
    case kTriggerEnemyUnitUndetectable:
        result = IsHiddenFrom(unit, mTargetUnit);
        break;
#endif
    case kTriggerCalamityTargetStillValid:
        result = FUN_0060e793(unit);
        break;
    default:
        result = EEUnitGoal::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

void EEUGCastCalamity::FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by)
{
    if (mTargetUnit != NULL && mTargetUnit->mComplexUnit == unit) {
        mTargetUnit->FUN_004fcad3();
        mTargetUnit = other;
        mTargetUnit->Reference();
    }
}

S32 EEUGCastCalamity::FUN_004c2099()
{
    return kStateReacquireGoal;
}
