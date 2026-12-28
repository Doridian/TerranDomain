#include "EEUGHealUnit.h"

#include "../lle/FSFile.h"
#include "../lle/UWideString.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "UnitFunctions.h"

const UString EEUGHealUnit::sStringID("EEUGHealUnit-StringID");

EEUGHealUnit::EEUGHealUnit(bool unknown1c) : EEUGLocation(unknown1c, false, false, 0)
{
    mHealee = NULL;
    mElapsedTime = 0;
    mKind = kGoalHealUnit;
}

EEUGHealUnit::EEUGHealUnit(EEComplexUnit *healee, bool unknown1c)
    : EEUGLocation(healee->mModel.GetLocation().GetPosition(), unknown1c, false, false, 0.0f, false, 0)
{
    mHealee = healee;
    mKind = kGoalHealUnit;
    mHealee->Reference();
    mElapsedTime = 0;
}

EEUGHealUnit::~EEUGHealUnit()
{
    if (mHealee != NULL) {
        mHealee->FUN_005e974d();
        mHealee->FUN_004fcad3();
        mHealee = NULL;
        mElapsedTime = 0;
    }
}

EEUnitGoal *EEUGHealUnit::FUN_0060a9cf()
{
    return new EEUGHealUnit(mHealee, GetUnknown1c());
}

void EEUGHealUnit::DumpOOSInformation(FILE *file)
{
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGHealUnit - Healee unit id is #%08x\n",
            mHealee != NULL ? mHealee->mUnitID : -1);
    fprintf(file, "OUT OF SYNCH DUMP:  EEUGHealUnit - Elasped Time in Milliseconds %d\n", mElapsedTime);
    EEUnitGoal::DumpOOSInformation(file);
}

S32 EEUGHealUnit::FUN_0060aa2a()
{
    S32 sum = (mHealee != NULL ? mHealee->mUnitID : 0) + mElapsedTime;
    return sum + EEUnitGoal::FUN_0060aa2a();
}

void EEUGHealUnit::FUN_0060aaa1(UWideString &text)
{
    UWideString line;
    text += "Heal\n";
    if (mHealee != NULL) {
        S32 hitPoints = mHealee->mHitPoints;
        S32 full = mHealee->mUpgrade->mHitPoints;
        // the class's name goes for the unit's, and what should be the first number for a share
        sprintf(line, "Target Unit: %s at (%d,%d)\nTarget Health: %d/%d (%.2f%%)\n", (const char *)mHealee->mClass->mName,
                mHealee->mTileX, mHealee->mTileY, hitPoints, full, (float)hitPoints / full);
        text += line;
    }
}

void EEUGHealUnit::FUN_0060aaf0(GE3DPoint &location)
{
    mHealee->FUN_00616b0c(location);
}

bool EEUGHealUnit::FUN_00612c2f(EEComplexUnit *unit, EEComplexUnit *healee)
{
    GE3DPoint healeeAt(0.0f, 0.0f, 0.0f);
    GE3DPoint at(0.0f, 0.0f, 0.0f);
    float range = unit->mClass->GetField_39c() * unit->mClass->GetField_39c();

    unit->FUN_00616b0c(at);
    healee->FUN_00616b0c(healeeAt);
    if (at.DistanceToSquared(healeeAt) <= range)
        return true;
    return false;
}

void EEUGHealUnit::FUN_0060ab08(EEComplexUnit *unit)
{
    if (unit->GetState() == kStateTurnToFaceHealee) {
        unit->SetPhysicsAction(1);
        if (!unit->GetClass()->FUN_0061fc51(unit, mHealee, false) && unit->mAnimation != 13)
            unit->FUN_005efd6d(13, -1, false);
        unit->FUN_005e9770();
    }
}

S32 EEUGHealUnit::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    U32 id = -1;
    bool hasHealee = false;

    S32 result = file.Read(hasHealee);
    if (result == keseOK && hasHealee) {
        result = file.Read(id);
        if (result == keseOK) {
            mHealee = (EEComplexUnit *)id;
            result = file.Read(mElapsedTime);
        }
    }
    return result;
}

S32 EEUGHealUnit::FUN_0060b3ee(U32 major, U32 minor)
{
    S32 result = keseOK;

    if (mHealee != NULL) {
        result = 3;
        EEUnit *unit = EEWorld::DAT_00918300.GetUnit((U32)mHealee);
        if (unit != NULL) {
            mHealee = unit->mComplexUnit;
            if (mHealee != NULL) {
                mHealee->Reference();
                result = keseOK;
            }
        } else {
            mHealee = NULL;
        }
    }
    return result;
}

S32 EEUGHealUnit::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    bool hasHealee = false;

    if (mHealee != NULL)
        hasHealee = true;
    S32 result = file.Write(hasHealee);
    if (result == keseOK && hasHealee) {
        U32 id = mHealee->mUnitID;
        result = file.Write(id);
        if (result == keseOK)
            result = file.Write(mElapsedTime);
    }
    return result;
}

void EEUGHealUnit::FUN_00612de9(EEComplexUnit *healee)
{
    if (mHealee != NULL)
        mHealee->FUN_004fcad3();
    mHealee = healee;
    if (mHealee != NULL)
        mHealee->Reference();
    mElapsedTime = 0;
}

bool EEUGHealUnit::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    bool result;

    switch (trigger) {
    case kTriggerTargetNeedsHealing: {
        S32 hitPoints = mHealee->mHitPoints;
        S32 full = mHealee->mUpgrade->mHitPoints;
        if (mHealee->FUN_005edc82() && (double)hitPoints / full <= unit->mClass->mField_3a0 &&
            (unit->mPlayer == mHealee->mPlayer ||
             mHealee->GetPlayer()->mIsEnemy[unit->mPlayer->mPlayerNumber] == 0))
            result = true;
        else
            result = false;
        break;
    }
    case kTriggerHealeeInHealingRange:
        result = FUN_00612c2f(unit, mHealee);
        break;
    case kTriggerGoalIsHeal:
        result = true;
        break;
    case kTriggerFacingHealee:
        result = unit->GetClass()->FUN_0061fc51(unit, mHealee, false);
        break;
    case kTriggerHealeeDestroyed:
        result = mHealee->mHitPoints <= 0;
        break;
    case kTriggerHealeeNoLongerVisible:
        if (unit->GetPlayer()->Slot74() && !FUN_00631b64(mHealee, unit->GetPlayer(), true))
            result = true;
        else
            result = false;
        break;
    default:
        result = EEUGLocation::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

void EEUGHealUnit::FUN_0060d7a5(EEComplexUnit *unit)
{
    U32 elapsed = gPhysicsThread->mTickMilliseconds;
    if (elapsed == 0)
        elapsed = 1;
    if (unit->GetState() == kStateHealUnit && mHealee != NULL && !EEWorld::DAT_00918300.mUnknownba0 &&
        mHealee->mHitPoints > 0 &&
        (unit->mPlayer == mHealee->mPlayer || mHealee->GetPlayer()->mIsEnemy[unit->mPlayer->mPlayerNumber] == 0)) {
        mElapsedTime += elapsed;
        if (mElapsedTime > 1000) {
            S32 healing(unit->mUpgrade->mHealingPoints);
            mHealee->FUN_00616f30(healing + mHealee->GetHitPoints() < mHealee->mUpgrade->mHitPoints
                                      ? healing + mHealee->mHitPoints
                                      : mHealee->mUpgrade->GetHitPoints());
            mElapsedTime -= 1000;
        }
    }
}

void EEUGHealUnit::FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by)
{
    if (unit == mHealee)
        FUN_00612de9(other);
}

bool EEUGHealUnit::FUN_004c209f(EEComplexUnit *unit)
{
    bool result = false;
    if (FUN_00630e07(unit, mHealee))
        result = true;
    return result;
}

S32 EEUGHealUnit::FUN_004c2099()
{
    return kStateTurnToFaceHealee;
}

// the same code as others, which the linker folds
EEComplexUnit *EEUGHealUnit::FUN_004a9a9e() const
{
    return mHealee;
}
