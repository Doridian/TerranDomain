#include "EEUGAttackUnit.h"

#include "../common/Edition.h"
#include "../lle/FSFile.h"
#include "../lle/UWideString.h"
#include "DbFamily.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEGraphicObject.h"
#include "EEPlayer.h"
#include "EEUCGate.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/Calamities.h"
#endif

#define VERIFY_AT(line, condition) \
    ES_VERIFY_AT("C:\\sssi development\\Empire Earth\\Units\\EEUGAttackUnit.cpp", line, condition)

const UString EEUGAttackUnit::sDataStringID("EEUGAttackUnit-Data");

EEUGAttackUnit::EEUGAttackUnit(EEComplexUnit *unit, EEUnit *target, bool unknown1c)
    : EEUnitGoal(kGoalAttackUnit, unknown1c)
{
    EEUnit *part = target;
    mAttackingUnit = unit;
    if (target->mLink != NULL) {
        EEComplexUnit *complex = target->mComplexUnit;
        if (unit != NULL && !unit->GetPlayer()->Slot74() && !mAttackingUnit->mClass->mIsProjectile)
            complex->mUnknown318++;
        if (complex->mUnknown1d0 != NULL && complex->mUnknown1cc == NULL &&
            unit->mClass->mClassType != kClassLandPriest && unit->mClass->mClassType != kClassNavalPriest &&
            unit->mClass->mClassType != kClassHelicopterPriest)
            part = FUN_006311a8(mAttackingUnit, complex);
    }
    mTargetUnit = part;
    if (part != NULL) {
        EEUUGetIsUnitClassTargetable(part->mClass);
        part->Reference();
        mLastKnownTargetX = part->mTileX;
        mLastKnownTargetY = part->mTileY;
    } else {
        mLastKnownTargetX = kOffTheMap;
        mLastKnownTargetY = kOffTheMap;
    }
    // the middle of its tile
    mActualDestination.SetX(target->mTileX);
    mActualDestination.SetX(mActualDestination.GetX() + 0.5f);
    mActualDestination.SetY(target->mTileY);
    mActualDestination.SetY(mActualDestination.GetY() + 0.5f);
    mActualDestination.SetZ(0.0f);
    if (mAttackingUnit != NULL && mTargetUnit != NULL && mTargetUnit->mClass->mFamily != 17)
        mAttackingUnit->GetPlayer()->AddAttacker();
    mUnknown3c = 0;
}

EEUGAttackUnit::~EEUGAttackUnit()
{
    if (mAttackingUnit != NULL && mTargetUnit != NULL && mTargetUnit->mClass->mFamily != 17)
        mAttackingUnit->GetPlayer()->RemoveAttacker();
    if (mTargetUnit != NULL) {
        if (mAttackingUnit != NULL && !mAttackingUnit->GetPlayer()->Slot74()) {
            EEComplexUnit *target = mTargetUnit->mComplexUnit;
            if (target != NULL && !mAttackingUnit->mClass->mIsProjectile && target->mUnknown318 > 0)
                target->mUnknown318--;
        }
        mTargetUnit->FUN_004fcad3();
    }
}

void EEUGAttackUnit::FUN_006283f8(EEComplexUnit *unit, GE3DPoint &location)
{
    if (mTargetUnit->mComplexUnit != NULL && mTargetUnit->mComplexUnit->mVelocity > 0.0f)
        FUN_0062c963(mAttackingUnit, mTargetUnit, location);
    else
        FUN_0062cf6a(mAttackingUnit, mTargetUnit, location);
    FUN_0060b9e8(location);
    FUN_0060b9d8();
    if (unit->mActiveGroup != NULL)
        unit->mActiveGroup->FUN_005df33d(unit, location);
}

void EEUGAttackUnit::FUN_0060af6f(EEComplexUnit *unit)
{
#ifdef PORT
    if (mTargetUnit == NULL)
        return;
#endif
    if (mTargetUnit->mClass->mClassType == kClassGate)
        FUN_0060b544(FUN_006311a8(mAttackingUnit, mTargetUnit->mComplexUnit));
}

void EEUGAttackUnit::DumpOOSInformation(FILE *file)
{
    fprintf(file, "EEUGAttackUnit::DumpOOSInformation - The Actual Destination is (%6.6f, %6.6f, %6.6f)\n",
            mActualDestination.GetX(), mActualDestination.GetY(), mActualDestination.GetZ());
    fprintf(file, "EEUGAttackUnit::DumpOOSInformation - The attacking unit #%08x is a %s\n", mAttackingUnit->mUnitID,
            (const char *)mAttackingUnit->mClass->mName);
    fprintf(file, "EEUGAttackUnit::DumpOOSInformation - The target unit #%08x\n",
            mTargetUnit != NULL ? mTargetUnit->mUnitID : -1);
    fprintf(file, "EEUGAttackUnit::DumpOOSInformation - The last known target X,Y(%d, %d)\n", mLastKnownTargetX,
            mLastKnownTargetY);
    EEUnitGoal::DumpOOSInformation(file);
}

EEUnitGoal *EEUGAttackUnit::FUN_0060a9cf()
{
#ifdef PORT
    EEUGAttackUnit *copy = new EEUGAttackUnit(mAttackingUnit, mTargetUnit, GetUnknown1c());
    copy->mConquest40 = mConquest40;
    return copy;
#else
    return new EEUGAttackUnit(mAttackingUnit, mTargetUnit, GetUnknown1c());
#endif
}

S32 EEUGAttackUnit::FUN_0060aa2a()
{
    float value;
    S32 sum;

    value = mActualDestination.GetX();
    sum = *(S32 *)&value;
    value = mActualDestination.GetY();
    sum += *(S32 *)&value;
    value = mActualDestination.GetZ();
    sum += *(S32 *)&value;
    sum += mAttackingUnit != NULL ? mAttackingUnit->mUnitID : 0;
    sum += (mTargetUnit != NULL ? mTargetUnit->mUnitID : 0) + mLastKnownTargetX + mLastKnownTargetY;
    return sum + EEUnitGoal::FUN_0060aa2a();
}

void EEUGAttackUnit::FUN_0060aa52(UWideString &text)
{
    UWideString line;

    text += "attack";
    if (mTargetUnit != NULL) {
        sprintf(line, " unit (uid %d, hp %d):", mTargetUnit->mUnitID & 0xffffff, mTargetUnit->mHitPoints);
        text += line;
    }
}

void EEUGAttackUnit::FUN_0060aaa1(UWideString &text)
{
    UWideString line;

    text += "Attack\n";
    if (mTargetUnit != NULL) {
        S32 hitPoints = mTargetUnit->mHitPoints;
        S32 most = mTargetUnit->mUpgrade->mHitPoints;
        sprintf(line, "Target Unit: %s at (%d,%d)\nTarget Health: %d/%d (%.2f%%)\n",
                (const char *)mTargetUnit->mClass->mName, mTargetUnit->mTileX, mTargetUnit->mTileY, hitPoints, most,
                (KEPT)hitPoints / most);
        text += line;
    }
}

bool EEUGAttackUnit::FUN_0060b175(EEComplexUnit *unit)
{
    bool result = false;

    if (mTargetUnit->mClass->mClassType == kClassGate) {
        EEUCGate *gateClass = dynamic_cast<EEUCGate *>(mTargetUnit->mClass);
        EEComplexUnit *gate = mTargetUnit->mComplexUnit;
        if (!gateClass->FUN_00414bea(gate) && gate->GetFirstPart()->GetState() != kStateClosed)
            result = true;
        else
            result = false;
    }
    return result;
}

bool EEUGAttackUnit::FUN_0060b1ea(EEComplexUnit *unit)
{
    U2DPoint<S32> tile;
    bool result;

    if ((!unit->mClass->mField_3b0 || (result = unit->FUN_005ecad0(mTargetUnit))) &&
        (result = FUN_0062d696(unit, mTargetUnit->GetComplexUnit(), tile)) && (result = mUnknown18 <= 25))
        return result;
    EEComplexUnit *target = mTargetUnit->mComplexUnit;
    if (target != NULL && !unit->FUN_005ec9bb(target, true))
        unit->FUN_005e8651(target);
    return result;
}

void EEUGAttackUnit::FUN_0060aaf0(GE3DPoint &location)
{
    location = mActualDestination;
}

S32 EEUGAttackUnit::FUN_006285bf()
{
    return mUnknown18 + 1;
}

void EEUGAttackUnit::FUN_0060ab08(EEComplexUnit *unit)
{
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit: {
        if (unit->mCurrentPhysicsAction != 1)
            unit->mCurrentPhysicsAction = 1;
        U32 animation = SHOT_ANIMATION(unit);
        U32 frame = unit->FUN_006178fb()->mField_90[animation];
        unit->FUN_005efd6d(animation, -1, false);
        if (frame == unit->mModel.GetFrame())
            unit->mClass->FUN_0061e11c(unit);
        else
#ifdef PORT
            unit->StartReload(unit->mUpgrade->mReloadTime);
#else
            unit->SetReloadTime(unit->mUpgrade->mReloadTime);
#endif
        if (unit->mUnknown2ac != 0)
            unit->mUnknown2ac = 0;
        unit->FUN_005e9770();
        FUN_004c2085(0);
        break;
    }
    case kStateFaceEnemyUnit:
        if (unit->mCurrentPhysicsAction != 1)
            unit->mCurrentPhysicsAction = 1;
        if (!unit->mClass->FUN_0061fc51(unit, mTargetUnit, false) && unit->mAnimation != 13)
            unit->FUN_005efd6d(13, -1, false);
        unit->FUN_005e9770();
        break;
    case kStateChangeTargetForSpecialEnemy:
        FUN_0060af6f(unit);
        break;
    }
}

void EEUGAttackUnit::FUN_0060b380(EEComplexUnit *unit)
{
    mAttackingUnit = unit;
}

S32 EEUGAttackUnit::FUN_006285c3(U32 major, U32 minor, FSFile &file)
{
    U32 id;

    S32 result = EEUnitGoal::FUN_006285c3(major, minor, file);
    if (result == keseOK)
        result = file.Read(id);
    if (result == keseOK)
        mTargetUnit = (EEUnit *)id;
    result = file.Read(id);
    if (result == keseOK) {
        mAttackingUnit = (EEComplexUnit *)id;
        result = file.Read(mLastKnownTargetX);
    }
    if (result == keseOK)
        result = file.Read(mLastKnownTargetY);
#ifdef PORT
    mConquest40 = false;
    if (result == keseOK && IsConquestFile(major, minor))
        result = file.Read(mConquest40);
#endif
    return result;
}

S32 EEUGAttackUnit::FUN_0060b3ee(U32 major, U32 minor)
{
    S32 result = 3;

    if ((U32)mTargetUnit != 0xffffffff) {
        mTargetUnit = EEWorld::DAT_00918300.GetUnit((U32)mTargetUnit);
        if (mTargetUnit != NULL) {
            mTargetUnit->Reference();
            result = keseOK;
            if (mLastKnownTargetX == 0 && mLastKnownTargetY == 0) {
                mLastKnownTargetX = mTargetUnit->mTileX;
                mLastKnownTargetY = mTargetUnit->mTileY;
            }
            if ((U32)mAttackingUnit != 0xffffffff) {
                mAttackingUnit =
                    dynamic_cast<EEComplexUnit *>(EEWorld::DAT_00918300.GetUnit((U32)mAttackingUnit));
                if (mAttackingUnit != NULL) {
                    mAttackingUnit->GetPlayer()->AddAttacker();
                    result = keseOK;
                }
            } else {
                mAttackingUnit = NULL;
            }
        } else {
            mTargetUnit = NULL;
            mAttackingUnit = NULL;
        }
    } else {
        mTargetUnit = NULL;
        mAttackingUnit = NULL;
    }
    return result;
}

void EEUGAttackUnit::FUN_00628690(EEComplexUnit *unit)
{
    unit->FUN_005efcf0(kStateInitialAttackState);
    unit->mClass->FUN_0061ad41(unit);
}

S32 EEUGAttackUnit::FUN_006286af(U32 major, U32 minor, FSFile &file)
{
    S32 result = EEUnitGoal::FUN_006286af(major, minor, file);
    if (result == keseOK) {
        U32 targetID = mTargetUnit != NULL && mTargetUnit->mHitPoints > 0 ? mTargetUnit->mUnitID : -1;
        U32 id = targetID;
        result = file.Write(id);
    }
    if (result == keseOK) {
        U32 unitID = mAttackingUnit != NULL ? mAttackingUnit->mUnitID : -1;
        U32 id = unitID;
        result = file.Write(id);
    }
    if (result == keseOK)
        result = file.Write(mLastKnownTargetX);
    if (result == keseOK)
        result = file.Write(mLastKnownTargetY);
#ifdef PORT
    if (result == keseOK && IsConquestFile(major, minor))
        result = file.Write(mConquest40);
#endif
    return result;
}

void EEUGAttackUnit::FUN_0060b544(EEUnit *inTarget)
{
    if (mTargetUnit != NULL)
        mTargetUnit->FUN_004fcad3();
    mTargetUnit = inTarget;
    if (inTarget != NULL) {
        VERIFY_AT(719, ::EEUUGetIsUnitClassTargetable(inTarget->GetClass()) == true);
        VERIFY_AT(720, inTarget->GetClass()->GetWeapon() >= 0 && inTarget->GetClass()->GetWeapon() < keeucwTotal);
        mTargetUnit->Reference();
        mLastKnownTargetX = inTarget->mTileX;
        mLastKnownTargetY = inTarget->mTileY;
    } else {
        mLastKnownTargetX = kOffTheMap;
        mLastKnownTargetY = kOffTheMap;
    }
}

#ifdef PORT
// What can't be said of a target that is gone
static bool NeedsTarget(U32 trigger)
{
    switch (trigger) {
    case kTriggerUnitInWeaponRange:
    case kTriggerEnemyUnitNoLongerVisible:
    case kTriggerEnemyUnitInsideFiringArch:
    case kTriggerEnemyUnitLeftLOS:
    case kTriggerEnemyUnitMoving:
    case kTriggerFacingEnemyUnit:
    case kTriggerUnitOnTileBorderingTarget:
    case kTriggerEnemyUnitMoved:
    case kTriggerCeaseFire:
    case kTriggerEnemyIsBuilding:
    case kTriggerBlockedByWall:
    case kTriggerTargetIsSpecialEnemy:
    case kTriggerEnemyUnitHasNotMovedOneTile:
    case kTriggerEnemyUnitReachable:
        return true;
    default:
        return false;
    }
}
#endif

bool EEUGAttackUnit::FUN_0062871e(EEComplexUnit *unit, U32 trigger)
{
    bool result = false;
#ifdef PORT
    if (mTargetUnit == NULL) {
        if (trigger == kTriggerEnemyUnitDestroyed || trigger == kTriggerUnitNotOnMap)
            return true;
        if (NeedsTarget(trigger))
            return false;
    }
#endif
    S32 x = 0;
    S32 y;
    EEUnit *between;

    switch (trigger) {
    case kTriggerEnemyUnitDestroyed:
        if (mTargetUnit->mHitPoints <= 0 || mTargetUnit->mTileX == kOffTheMap)
            result = true;
        else
            result = false;
#ifdef PORT
        if (!result && IsConquest())
            result = IsHiddenFrom(unit, mTargetUnit);
#endif
        break;
#ifdef PORT
    case kTriggerEnemyUnitUndetectable:
        result = IsHiddenFrom(unit, mTargetUnit);
        break;
#endif
    case kTriggerUnitNotOnMap:
        result = mTargetUnit->mTileX == kOffTheMap;
        break;
    case kTriggerUnitInWeaponRange:
        result = unit->FUN_005f0ce8(mTargetUnit);
        break;
    case kTriggerEnemyUnitNoLongerVisible:
        if ((unit->GetPlayer()->Slot74() || unit->mUpgrade->GetRange() > unit->mUpgrade->GetLineOfSight()) &&
            !FUN_00631b64(mTargetUnit, unit->GetPlayer(), false))
            result = true;
        else
            result = false;
        break;
    case kTriggerEnemyUnitInsideFiringArch:
        result = unit->GetClass()->FUN_0061fc51(unit, mTargetUnit, true);
        break;
    case kTriggerEnemyUnitLeftLOS: {
        float lineOfSight = unit->mUpgrade->mLineOfSight;
        if (unit->mUpgrade->mRange > lineOfSight)
            result = !FUN_00631b64(mTargetUnit, unit->GetPlayer(), false);
        else if (unit->FUN_00489d06(mTargetUnit) > lineOfSight * lineOfSight)
            result = true;
        else
            result = false;
        break;
    }
    case kTriggerEnemyUnitMoving: {
        EEComplexUnit *target = mTargetUnit->mComplexUnit;
        if (target != NULL && target->mVelocity > 0.0f && !unit->GetClass()->FUN_0061fc51(unit, target, true))
            result = true;
        else
            result = false;
        break;
    }
    case kTriggerFacingEnemyUnit:
        result = unit->GetClass()->FUN_0061fc51(unit, mTargetUnit, false);
        break;
    case kTriggerReadyToFireAgain:
        result = unit->mReloadTime >= unit->mUpgrade->mReloadTime;
        break;
    case kTriggerUnitOnTileBorderingTarget:
        result = unit->FUN_005f1089(mTargetUnit);
        break;
    case kTriggerAttackerIsRangedUnit:
        if (unit->mUpgrade->mRange > 1.0f)
            result = true;
        else
            result = false;
        break;
    case kTriggerTargetIsNotDefensiveBuilding:
        if (mTargetUnit != NULL && mTargetUnit->mClass->Slot54() && mTargetUnit->mUpgrade->mAttack == 0.0f)
            result = true;
        else
            result = false;
        break;
    case kTriggerEnemyUnitMoved:
        if (mTargetUnit->mTileX != mLastKnownTargetX)
            result = true;
        else if (mTargetUnit->mTileY != mLastKnownTargetY)
            result = true;
        else
            result = false;
        break;
    case kTriggerCeaseFire:
        if ((mTargetUnit->GetPlayer() == unit->GetPlayer() ||
             unit->GetPlayer()->mIsEnemy[mTargetUnit->GetPlayer()->mPlayerNumber] == 0) &&
            unit->mUnknown200 == NULL)
            result = true;
        else
            result = false;
        break;
    case kTriggerEnemyIsBuilding:
        result = mTargetUnit->mClass->mFamily == 3;
        break;
    case kTriggerBlockedByWall:
        if (!unit->mUpgrade->mField_219)
            result = FUN_00637f5a(unit, mTargetUnit, &between, &x, &y);
        break;
    case kTriggerTargetIsSpecialEnemy:
        result = FUN_0060b175(unit);
        break;
    case kTriggerEnemyUnitHasNotMovedOneTile:
        if (mTargetUnit->mTileX == mLastKnownTargetX && mTargetUnit->mTileY == mLastKnownTargetY)
            result = true;
        else
            result = false;
        break;
    case kTriggerEnemyUnitReachable:
        result = FUN_0060b1ea(unit);
        break;
    case kTriggerEnemyUnitInLOS:
        result = FUN_0062f730(unit);
        break;
    default:
        result = EEUnitGoal::FUN_0062871e(unit, trigger);
        break;
    }
    return result;
}

void EEUGAttackUnit::FUN_0060b931(EEComplexUnit *unit, EEComplexUnit *other, EEComplexUnit *by)
{
    if (unit == mAttackingUnit) {
        mAttackingUnit = (EEComplexUnit *)other;
    } else if (mTargetUnit != NULL && mTargetUnit->mComplexUnit != NULL && mTargetUnit->mComplexUnit == unit) {
        mTargetUnit->FUN_004fcad3();
        mTargetUnit = other;
        mTargetUnit->Reference();
    }
}

bool EEUGAttackUnit::FUN_004c209f(EEComplexUnit *unit)
{
    bool result = false;

    if (mTargetUnit != NULL && mTargetUnit->GetPlayer() != unit->GetPlayer() &&
        unit->GetPlayer()->mIsEnemy[mTargetUnit->GetPlayer()->mPlayerNumber] != 0) {
        S32 ammo = unit->mClass->mAmmoType;
        if (ammo >= 0) {
            EEUnitClass *targetClass = mTargetUnit->mClass;
            S32 family = targetClass->mFamily;
            if (targetClass->FUN_00605664() && DAT_008d200c[family][ammo] > 0.0f)
                result = true;
            else
                result = false;
        } else {
            result = true;
        }
    }
    return result;
}

GE3DPoint &EEUGAttackUnit::FUN_0060b9d4()
{
    return mActualDestination;
}

void EEUGAttackUnit::FUN_0060b9d8()
{
    mLastKnownTargetX = mTargetUnit->mTileX;
    mLastKnownTargetY = mTargetUnit->mTileY;
}

void EEUGAttackUnit::FUN_0060b9e8(const GE3DPoint &location)
{
    mActualDestination = location;
}

void EEUGAttackUnit::FUN_004c2085(U32 value)
{
    mUnknown18 = value;
    if (value == 0)
        mUnknown3c = 0;
}
