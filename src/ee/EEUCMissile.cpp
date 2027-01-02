#include "EEUCMissile.h"

#include "../common/Edition.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GETransformation.h"
#include "../lle/SESoundManager.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPhysicsModel.h"
#include "EEPlayer.h"
#include "EESoundObject.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/EEE2DBattlefieldAmbient.h"
#include "EEMiniMap.h"
#include "UnitClassRows.h"
#endif

const U32 kUnitMissileBase = 67;

extern const float kHigher;                 // over what isn't its target (our name)

// Whether it hits the ground
bool EEUCMissile::FUN_00605c01(EEComplexUnit *unit)
{
    EEUnitGoal *goal = unit->mCurrentGoal;
    GE3DPoint location(unit->mModel.GetLocation().GetPosition());
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    bool result = false;
    float height = 0.0f;
    GETransformation place(true);
    S32 x;
    S32 y;
    bool isThere;

    if (goal != NULL) {
        goal->FUN_0060aaf0(ground);
        isThere = goal->mKind != kGoalAttackGround && location.DistanceToSquared(ground) <= 2.25f;
    } else
        isThere = false;
#ifdef PORT
    bool isOfPower = IsConquest() && unit->mUnknown1c0 != NULL && unit->mUnknown1c0->mIndex == kMissileBaseOfPower;
    if (IsConquest() && (goal == NULL || (isOfPower && goal->mKind != kGoalAttackGround)))
        return false;
#endif
    if (unit->mFlightTime == 0 && !isThere) {
        if (unit->mCurrentGoal->mKind == kGoalAttackUnit
            && !FUN_00605d3c(unit, ((EEUGAttackUnit *)unit->mCurrentGoal)->mTargetUnit))
            height = kHigher;
#ifdef PORT
        if (isOfPower
            && EEWorld::DAT_00918300.GetMap()->FUN_004039ac(URound(ground.GetX()), URound(ground.GetY())) == unit->mTile)
            height = kHigher;
#endif
        EEWorld::DAT_00918300.GetMap()->FUN_004c0201(location, ground);
        if (location.GetZ() < ground.GetZ() + height && ground.GetZ() >= 0.0f
            && unit->mUnknown1c0->mIndex != kUnitMissileBase) {
            unit->FUN_005ee7d7(location);
            place = unit->mModel.GetLocation();
            place.SetZ(place.GetZ() + height);
            FUN_0063854f(place, unit, x, y);
            result = unit->mCurrentGoal->mKind == kGoalAttackGround;
#ifdef PORT
            if (result)
                LeaveMarks(unit, ground);
#endif
        }
    }
    return result;
}

const float kHigher = 0.3f;

// Over any part of it
bool FUN_00605d3c(EEComplexUnit *unit, EEUnit *target)
{
    EEComplexUnit *part = target->mComplexUnit;
    RTSTile *tile = unit->mTile;
    bool result = false;

    if (part != NULL) {
        while (part->mUnknown1cc != NULL)
            part = part->mUnknown1cc;
        for (EEComplexUnit *each = part; each != NULL && !result; each = each->mUnknown1d0) {
            U32 size = each->mClass->mField_194;
            if (size == 1)
                result = tile == each->mTile;
            else {
                for (U32 x = each->mTileX; x < each->mTileX + size && !result; x++) {
                    for (U32 y = each->mTileY; y < each->mTileY + size && !result; y++)
                        result = tile == EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
                }
            }
        }
    } else
        result = tile == target->mTile;
    return result;
}

// Whether it falls into water that it can't enter
bool EEUCMissile::FUN_00605e0c(EEComplexUnit *unit)
{
    GE3DPoint location(unit->mModel.GetLocation());
    bool result = false;
    GE3DPoint place(0.0f, 0.0f, 0.0f);

    if (location.GetZ() <= 0.0f && !mCanEnter[unit->mTile->mTerrainType]) {
        place.SetX(location.GetX());
        place.SetY(location.GetY());
        place.SetZ(0.0f);
        unit->FUN_005f05bd(new EEUGAttackGround(place, false), false, 0);
        result = true;
    }
    return result;
}

void EEUCMissile::FUN_0061ad41(EEComplexUnit *unit)
{
    float volume;
    float pan;
    float pitch;
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    EEUGAttackUnit *goal = (EEUGAttackUnit *)unit->mCurrentGoal;

#ifdef PORT
    // The Art of Conquest's scripts do with HitTarget what the base game's do with Dying
    U32 state = unit->GetState();
    if (IsConquest()) {
        if (state == kStateDying) {
            EEUnitClass::FUN_0061ad41(unit);
            return;
        }
        if (state == kStateHitTarget)
            state = kStateDying;
    }
    switch (state) {
#else
    switch (unit->GetState()) {
#endif
    case kStateSelectNewTarget:
        if (goal->mTargetUnit->mHitPoints < 1) {
            unit->FUN_005efcf0(kStateDying);
            FUN_0061ad41(unit);
        } else
            goal->FUN_0060b544(goal->mTargetUnit->mComplexUnit->mUnknown1d8);
        break;
#ifdef PORT
    case kStateSwitchToAttackGround: {
        goal->FUN_0060aaf0(location);
        unit->FUN_005f05bd(new EEUGAttackGround(location, goal->mUnknown1c), false, 0);
        unit->FUN_005efcf0(kStateAdvance);
        FUN_0061ad41(unit);
        break;
    }
#endif
    case kStateDying: {
        unit->mModel.GetLocation().GetPosition(location);
        if (location.GetZ() < 0.0f && unit->mTile->mHeight < 0.0f && goal->mKind != kGoalAttackUnit
            && mField_260 != NULL) {
            location.SetZ(0.0f);
            EEWorld::DAT_00918300.mEffects->FUN_004fb842(location, mField_260, 0);
        } else if (mField_24c != NULL) {
            if (location.GetZ() < unit->GetTile()->GetHeight())
                EEWorld::DAT_00918300.GetMap()->FUN_004c0201(location, ground);
            else
                ground = location;
            unit->mModel.SetLocationXYZ(ground);
            EEWorld::DAT_00918300.mEffects->FUN_004fae07(unit, mField_24c, 0, 0, 0, 0);
        }
        EESoundObject *sound = unit->mUpgrade->mField_164;
        if (sound != NULL) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            gSoundManager->Play(sound->GetSound(), volume, pan, pitch, sound->IsLooping(), NULL);
        }
        unit->SetPhysicsAction(2);
        unit->FUN_005efd6d(4, -1, false);
        unit->FUN_005e9770();
#ifdef PORT
        bool isOfPower = IsConquest() && unit->mClass->mIndex == kBaseMissile;
        if (!IsConquest() || unit->mHitPoints > 0)
            FUN_0061e11c(unit);
        if (unit->mCurrentGoal->mKind == kGoalAttackUnit || (isOfPower && unit->mCurrentGoal->mKind == kGoalAttackGround)) {
            unit->FUN_005efcf0(kStateDead);
            FUN_0061ad41(unit);
            if (isOfPower) {                        // it was one of the player's units
                unit->GetPlayer()->RemoveUnknownb10(unit->mClass->FUN_00605692());
                DAT_009428a8->FUN_00515d68(unit, unit->mTileX, unit->mTileY, kOffTheMap, kOffTheMap);
            }
        }
#else
        FUN_0061e11c(unit);
        if (unit->mCurrentGoal->mKind == kGoalAttackUnit) {
            unit->FUN_005efcf0(kStateDead);
            FUN_0061ad41(unit);
        }
#endif
        break;
    }
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

void EEUCMissile::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
    unit->mUnknown118 = unit->mModel.GetLocation().GetPosition();
    unit->FUN_0054a55b(0.0f);
#ifdef PORT
    if (IsConquest() && unit->mClass->mIndex == kBaseMissile)
        return;                                     // it waits in its base
#endif
    unit->FUN_005efd6d(13, -1, false);
    unit->FUN_005efcf0(kStateAdvance);
    FUN_0061ad41(unit);
}

// It starts straight up
bool EEUCMissile::FUN_00606109(EEComplexUnit *unit, const GE3DPoint &)
{
    GETransformation turn;
    EEUnitClass *from = unit->mUnknown1c0;
    GETransformation location(true);
    S32 x;
    S32 y;

    turn.SetOrientationYPR(0.0f, from->mField_210, 0.0f);
    unit->mModel.GetLocation().Apply(turn, location);
    FUN_0063854f(location, unit, x, y);
    unit->SetFlightTime(from->mMissileDelayTime);
    unit->FUN_0054a55b(0.0f);
    return true;
}

S32 EEUCMissile::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;
    bool isTrue = false;

    switch ((U32)trigger) {
    case kTriggerDyingAnimationFinished:
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit)
            isTrue = true;
        else {
            if (EEUnitClass::FUN_0061b677(unit, trigger))
                isTrue = true;
        }
        break;
    case kTriggerResourcesRottedAway:
    case kTriggerUnitRottedAway:
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit)
            isTrue = true;
        else {
            if (EEUnitClass::FUN_0061b677(unit, trigger))
                isTrue = true;
        }
        break;
    case kTriggerProjectileHitUnit: {
        EEUnit *target = FUN_0061f6a4(unit);
        if (target != NULL) {
            unit->FUN_005f05bd(new EEUGAttackUnit(unit, target, false), false, 0);
            isTrue = true;
        }
        break;
    }
    case kTriggerProjectileHitGround:
        isTrue = FUN_00605c01(unit);
        break;
    case kTriggerProjectileHitWater:
        isTrue = FUN_00605e0c(unit);
        break;
    case kTriggerUnitTargetNoLongerValid:
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalAttackUnit) {
            EEUGAttackUnit *goal = (EEUGAttackUnit *)unit->mCurrentGoal;
            if (goal->mTargetUnit->mHitPoints < 1)
                isTrue = true;
            else {
                EEComplexUnit *complexUnit = goal->mTargetUnit->mComplexUnit;
                isTrue = complexUnit != NULL && complexUnit->mUnknown1d8 != NULL;
            }
        }
        break;
#ifdef PORT
    case kTriggerUnitHitSpace:
        break;
#endif
    case kTriggerNewTargetSelected:
        isTrue = true;
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

void EEUCMissile::FUN_00606844(EEComplexUnit *unit)
{
    if (unit->mHitPoints > 0 && mField_258 != NULL && unit->mVelocity != 0.0f
        && (U32)mField_258->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624ced(unit);
}

void EEUCMissile::FUN_00604e69(EEComplexUnit *unit)
{
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    FUN_00606844(unit);
    FUN_00625904(unit);
    if (unit->GetState() == kStateUnitRotting) {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
    }
    if (unit->mFlightTime != 0) {
        S32 passed = gPhysicsThread->mTickMilliseconds;
        if (passed == 0)
            passed = 1;
        S32 left = unit->mFlightTime - passed;
        if (left < 0)
            left = 0;
        unit->SetFlightTime(left);
    }
}

void EEUCMissile::FUN_006211ec(EEUnit *unit)
{
}

void EEUCMissile::FUN_00622544(EEUnit *unit)
{
}
