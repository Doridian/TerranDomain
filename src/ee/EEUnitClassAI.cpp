// EEUnitClass's part in the unit AI scripts (docs/UNITAI.md): what its units do
// as they enter a state, and which triggers are true. In the original this is
// the start of EEUnitClass.cpp.
#include "EEUnitClass.h"

#include "../lle/GEVector.h"
#include "../lle/UFloat.h"
#include "../lle/UMath.h"
#include "../lle/URandom.h"
#include "DbCPBehavior.h"
#include "DbFamily.h"
#include "EEAnimal.h"
#include "EEComplexUnit.h"
#include "EEComputerPlayer.h"
#include "EEGraphicObject.h"
#include "EEHerd.h"
#include "EEMap.h"
#include "EEPathManager.h"
#include "EEPlayer.h"
#include "EEUGAttackUnit.h"
#include "EEUGHealUnit.h"
#include "EEUGLocation.h"
#include "EEUnitBehavior.h"
#include "EEUnitClassUpgrade.h"
#include "EEUnitGoal.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "RTSPhysics.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

const float EEUnitClass::DAT_00832060 = -10000.0f;
const float EEUnitClass::DAT_00832064 = 0.5f;
const float EEUnitClass::DAT_00832068 = 1.5f;
S32 EEUnitClass::DAT_008abc7c = 4000;

bool EEUnitClass::FUN_0061ac11(EEComplexUnit *unit, EEUnitGoal *goal)
{
    bool isFound = false;
    unsigned char kind = goal != NULL ? goal->mKind : 0;
    bool isAttackMove = false;
    if (goal != NULL && kind == kGoalLocation)
        isAttackMove = !((EEUGLocation *)goal)->mIsForcedMove;

    if (unit->mUnknown2ac <= 0 || isAttackMove) {
        EEUnit *target;
        if (unit->mUnknown214 != DAT_00832060 && unit->mBehavior->mField_6f && (goal == NULL || !goal->mUnknown1c)) {
            target = FUN_0062ebee(unit, UMFloor(unit->mUnknown118.GetX()), UMFloor(unit->mUnknown118.GetY()), 1.0f);
        } else {
            target = FUN_0062ebd2(unit);
        }
#ifdef PORT
        if (target != NULL && mClassType == kClassPriestTower) {
            bool isProtected = false;
            if (target->GetComplexUnit() != NULL
                && (!CanConvert(unit, target->GetComplexUnit(), &isProtected) || isProtected))
                target = NULL;
        }
#endif
        if (target != NULL) {
            EEUnitGoal *attack = new EEUGAttackUnit(unit, target, false);
            if (goal != NULL && (kind == kGoalLocation || kind == kGoalPatrol || kind == kGoalExplore))
                unit->FUN_005f05bd(attack, true, 0);
            else
                unit->FUN_005f05bd(attack, false, 0);
            isFound = true;
            unit->GetPlayer()->FUN_0055609b(target);
        }
        unit->SetUnknown2ac(unit->mClass->mField_1dc);
    }
    return isFound;
}

void EEUnitClass::FUN_0061ad41(EEComplexUnit *unit)
{
    EEComplexUnit *healee;

    unit->FUN_005e974d();
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation:
    case kStateFaceEnemyUnit:
    case kStateCastCalamity:
    case kStateFaceLocation:
    case kStatePrepareToCastCalamity:
    case kStateCalamityPreCast:
    case kStateChangeTargetForSpecialEnemy:
    case kStateInsufficientResources:
    case kStateChangeTargetForSpecialRepair:
    case kStateReacquireEnemyUnit:
    case kStateFindUnexploredArea:
    case kStateLoadIntoContainer:
    case kStateUnloadTransport:
    case kStateMoveToRendezvous:
    case kStatePickedUpLoadableUnits:
    case kStateGetContainerProgress:
    case kStateGetNextTransportWaypoint:
    case kStateBumpExtraLoadableUnits:
    case kStateGarrisonUpgrade:
    case kStateWaitForGarrisonCost:
    case kStateWaitForPassengers:
    case kStateWaitForTransport:
    case kStateCannotReachContainer:
    case kStateTurnToFaceHealee:
        if (unit->mCurrentGoal != NULL)
            unit->mCurrentGoal->FUN_0060ab08(unit);
        break;
    case kStateAnimalParentalVengance:
        unit->mUnknown200->FUN_0049dee8(unit, true);
        break;
    case kStateAnimalRetaliation:
        if (unit->mUnknown200 != NULL)
            unit->mUnknown200->FUN_0049ca4a(unit);
        break;
    case kStateCheckRange:
        if (unit->mUnknown214 == DAT_00832060) {
            const GETransformation &location = unit->mModel.GetLocation();
            GEVector ahead(0.0f, 1.0f, 0.0f);
            GEVector direction;
            GE3DPoint place(location.GetX(), location.GetY(), 0.0f);
            location.Apply(ahead, direction);
            float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
            unit->FUN_005fe8e6(place);
            unit->SetUnknown214(yaw);
        }
        break;
    case kStateRetaliateAgainstAttacker:
        FUN_00623450(unit);
        break;
    case kStateRunFromAttacker:
        FUN_0062371e(unit);
        break;
    case kStateShouldIFollowEnemyUnit:
        if (unit->mUnknown214 == DAT_00832060) {
            const GETransformation &location = unit->mModel.GetLocation();
            GEVector ahead(0.0f, 1.0f, 0.0f);
            GEVector direction;
            GE3DPoint place(location.GetX(), location.GetY(), 0.0f);
            location.Apply(ahead, direction);
            float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
            unit->FUN_005fe8e6(place);
            unit->SetUnknown214(yaw);
        }
        break;
    case kStateWaitForReload:
#ifdef PORT
        if (!(unit->mClass->mTerrain & kUnitInAir) && mClassType != kClassSpaceFighter && unit->mAnimation != 0
            && unit->mAnimation != SHOT_ANIMATION(unit)
#else
        if (!(unit->mClass->mTerrain & kUnitInAir) && unit->mAnimation != 0
#endif
            && (!unit->mUpgrade->mField_219 || unit->mAnimation != 8)) {
            unit->SetPhysicsAction(3);
            unit->FUN_005efd6d(0, -1, true);
        }
        break;
    case kStateReturnToInitialContactLocation: {
        EEUnitGoal *way = new EEUGLocation(unit->mUnknown118, false, false, true, unit->mUnknown214, false, 0);
        EEUnitGoal *goal = unit->mCurrentGoal;
        if (goal != NULL && (goal->mKind == kGoalPatrol || goal->mKind == kGoalLocation || goal->mKind == kGoalExplore))
            unit->FUN_005f05bd(way, true, 0);
        else
            unit->FUN_005f05bd(way, false, 0);
        unit->SetUnknown2ac(0);
        break;
    }
    case kStatePostCalamityFlee:
        unit->FUN_005edf00(0);
        break;
    case kStateIdle: {
        unit->SetPhysicsAction(3);
        EEUnitClassUpgrade *upgrade = unit->mUpgrade;
        unit->mUnknown254 = -1;
        U32 animation = unit->mAnimation;
        if ((!Slot54() || mAttack > 0) && animation != 7 && (unit->mUpgrade->mField_219 || animation != 8)) {
            if (gPhysicsThread->mRandom.Generate() >= 0.5f && !unit->mUpgrade->mField_219)
                unit->FUN_005efd6d(8, -1, false);
            else
                unit->FUN_005efd6d(7, -1, false);
            unit->SetUnknown337(true);
            unit->SetUnknown2fc(gPhysicsThread->FUN_005531c2(0, upgrade->mGraphic->mField_8c[unit->mAnimation]));
        }
        unit->FUN_005e9770();
        if (mTerrain & 4)
            unit->FUN_005ea17a(false);
        unit->GetPlayer()->FUN_0055c567(unit);
        if (unit->mClass->mClassType != kClassLandCitizen && unit->mClass->mClassType != kClassNavalCitizen
            || unit->mUnknown1d8 == NULL || unit->FUN_005f3473(0).size() <= 1)
            unit->FUN_005eae25(0);
        unit->mUnknown214 = DAT_00832060;
        if (unit->mCurrentGoal == NULL)
            DAT_00917d00.FUN_004a35aa(unit, true);
        break;
    }
    case kStateReacquireGoal:
        if (unit->mCurrentGoal != NULL && unit->mCurrentGoal->mKind == kGoalLoadTransport)
            unit->mCurrentGoal->FUN_0060ab08(unit);
        break;
    case kStateDying:
        FUN_00620122(unit);
        break;
    case kStateResourcesRotting: {
        unit->SetPhysicsAction(6);
        if (!unit->mClass->mIsInSet9)
            unit->FUN_005efd6d(5, -1, false);
        unit->SetRottingAwayTime(0);
        unit->FUN_005eae25(0);
        EEComplexUnit *other = unit->mUnknown1d0;
        if (other != NULL) {
            other->FUN_005efcf0(kStateResourcesRotting);
            other->mClass->FUN_0061ad41(other);
        }
        break;
    }
    case kStateUnitRotting: {
        unit->GetPlayer()->FUN_00559e80(unit);
        unit->SetRottingAwayTime(mField_1a8);
        EEComplexUnit *other = unit->mUnknown1d0;
        if (other != NULL) {
            other->FUN_005efcf0(kStateUnitRotting);
            other->mClass->FUN_0061ad41(other);
        }
        break;
    }
    case kStateDead: {
        unit->SetPhysicsAction(6);
        unit->GetPlayer()->FUN_0055fd76(unit, false);
        for (EEComplexUnit *other = unit->mUnknown1d0; other != NULL; other = other->mUnknown1d0)
            unit->GetPlayer()->FUN_0055fd76(other, false);
        break;
    }
    case kStateResourcesDepleting:
        unit->SetPhysicsAction(3);
        break;
    case kStateKill:
        unit->FUN_00616c31(true, false, false);
        break;
#ifdef PORT
    case kStateKillSilently:
        unit->FUN_00616c31(false, false, false);
        break;
    case kStateFadingOutInSpace:
        for (EEComplexUnit *part = unit; part != NULL; part = part->mUnknown1d0)
            part->SetUnknown218(1.0f);
        break;
#endif
    case kStatePrepareToMove: {
        U32 attempts = unit->mCurrentGoal->mUnknown18;
        if (attempts <= (U32)unit->mCurrentGoal->FUN_006285bf()) {
            FUN_006222a8(unit);
        } else {
            unit->FUN_005efcf0(kStateIdle);
            unit->mClass->FUN_0061ad41(unit);
        }
        break;
    }
    case kStateFleeDanger:
        FUN_00620687(unit);
        break;
    case kStateGetNextPatrolPoint: {
        EEUnitGoal *goal = unit->mCurrentGoal;
        unit->mUnknown214 = DAT_00832060;
        if (goal != NULL && goal->mKind == kGoalPatrol)
            goal->FUN_0060ab08(unit);
        break;
    }
    case kStateGetNextAutoWaypoint:
        unit->FUN_005eae25(0);
        break;
    case kStateMoveToValidMapLocation:
        FUN_006220e8(unit);
        break;
    case kStateGetNextMoveWaypoint:
        FUN_00620c31(unit);
        break;
    case kStateRepathAroundObstacle:
        FUN_006225e7(unit);
        break;
    case kStateTurnToUnitFacing: {
        EEUnitGoal *goal = unit->mCurrentGoal;
        if (goal != NULL && goal->mKind == kGoalLocation && ((EEUGLocation *)goal)->FUN_00614f52(unit))
            break;
        unit->SetPhysicsAction(5);
        if (unit->mClass->mClassType == kClassLandCitizen && unit->mResourceAmount > 0 && unit->mClass->mField_19c == 0
            && unit->mAnimation != 2)
            unit->FUN_005efd6d(2, -1, false);
        else if (unit->mAnimation != 13)
            unit->FUN_005efd6d(13, -1, false);
        break;
    }
    case kStateAdvance:
        unit->SetPhysicsAction(0);
        unit->SetUnknown33f(false);
        if (unit->mClass->mClassType == kClassLandCitizen && unit->mResourceAmount > 0 && unit->mClass->mField_19c == 0)
            unit->FUN_005efd6d(2, -1, false);
        else
            unit->FUN_005efd6d(13, -1, false);
        break;
    case kStateStop:
        unit->SetPhysicsAction(4);
        if (gPhysicsThread->mRandom.Generate() >= 0.5f && !unit->mUpgrade->mField_219)
            unit->FUN_005efd6d(8, -1, false);
        else
            unit->FUN_005efd6d(7, -1, false);
        break;
    case kStateFindSafeLocation:
        FUN_00620207(unit);
        break;
    case kStateLookForHealee: {
        KEPT sight = unit->mUpgrade->mLineOfSight;
        EEUnitGoal *goal = unit->mCurrentGoal;
        healee = NULL;
        if (FUN_00620a68(unit, sight, healee)) {
            EEUnitGoal *heal = new EEUGHealUnit(healee, false);
            if (goal != NULL && (goal->mKind == kGoalPatrol || goal->mKind == kGoalLocation || goal->mKind == kGoalExplore))
                unit->FUN_005f05bd(heal, true, 0);
            else
                unit->FUN_005f05bd(heal, false, 0);
        }
        unit->SetUnknown22c(mField_398);
        break;
    }
    case kStateHealUnit:
        FUN_00621019(unit);
        break;
    default:
        return;
    }
    EEUnitGoal *goal = unit->mCurrentGoal;
    if (goal != NULL && !EEWorld::DAT_00918300.mUnknownb99)
        goal->FUN_004c208f(gPhysicsThread->mTime);
}

S32 EEUnitClass::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    EEUnitGoal *goal = unit->mUnknown1ec;
    S32 result = 0;
    EEUnit *target;
    bool is = false;

    if (goal == NULL || !goal->FUN_0062871e(unit, trigger)) {
        switch (trigger) {
        case kTriggerCanITargetEnemies:
            is = unit->mBehavior->mField_6e || FUN_0061c251(unit);
            break;
        case kTriggerAmIUnderAttack:
            is = (unit->mUnknown1dc != NULL ? unit->FUN_005f1214() : NULL) != NULL;
            break;
        case kTriggerAttackMoveEnabled: {
            unsigned char kind = goal != NULL ? goal->mKind : 0;
            is = kind == kGoalLocation && Slot10() && !((EEUGLocation *)goal)->mIsForcedMove;
            break;
        }
        case kTriggerReloaded:
            is = unit->mReloadTime == 0;
            break;
        case kTriggerAttackerIsNotBuilding:
            is = unit->mUnknown1dc != NULL && unit->mUnknown1dc->mClass->mFamily != 3;
            break;
        case kTriggerAttackerIsReachable:
            is = unit->mUnknown1dc != NULL && unit->FUN_005ecad0(unit->mUnknown1dc);
            break;
        case kTriggerCanDamageAttacker:
            if (unit->mUnknown1dc != NULL) {
                EEUnitClass *attacker = unit->mUnknown1dc->mClass;
                S32 ammo = unit->mClass->mAmmoType;
                S32 family = attacker->mFamily;
                is = attacker->FUN_00605664() && DAT_008d200c[family][ammo] != 0.0f;
            }
            break;
        case kTriggerCanFlee:
            is = unit->mBehavior->mField_70 && !FUN_0061c251(unit);
            break;
        case kTriggerCanIMoveFreely:
            is = unit->mBehavior->FUN_004d6b5b(unit) || FUN_0061c251(unit);
            break;
        case kTriggerCanIPursuePastInitialContactLOS:
            is = unit->mBehavior->mField_6d || FUN_0061c251(unit);
            break;
        case kTriggerEnemyInsideInitialContactLOS: {
            GE3DPoint location;
            unsigned char kind = goal != NULL ? goal->mKind : 0;
            if (kind == kGoalAttackUnit || kind == kGoalAttackGround) {
                FUN_00633413(unit, target, location, NULL);
                location.SetZ(0.0f);
                float range = unit->mUpgrade->mLineOfSight;
                is = unit->mUnknown118.DistanceToSquared(location) <= range * range;
            }
            break;
        }
        case kTriggerEnemyWithinMinimumRange: {
            GE3DPoint location;
            unsigned char kind = goal != NULL ? goal->mKind : 0;
            if (kind == kGoalAttackUnit || kind == kGoalAttackGround) {
                FUN_00633413(unit, target, location, NULL);
                float range = mMinRange;
                if (kind == kGoalAttackUnit) {
                    is = FUN_00633541(unit, target) < range * range;
                } else {
                    is = unit->FUN_0060a86b(location) < range * range;
                }
            }
            break;
        }
        case kTriggerHasValidInitialContactLocation:
            is = unit->mUnknown214 != DAT_00832060;
            break;
        case kTriggerIsAttackerInRetaliationRange:
            if (unit->mUnknown1dc != NULL) {
                if (unit->GetPlayer()->mComputerPlayer != NULL)
                    is = unit->GetIsWithin(unit->mUnknown1dc, unit->GetPlayer()->mComputerPlayer->mAttackResponseRange);
                else
                    is = unit->GetIsWithin(unit->mUnknown1dc, DAT_008cfa80[48].c);
            }
            break;
        case kTriggerReturnsToInitialContactLocation:
            is = unit->mBehavior->mField_6f && !FUN_0061c251(unit);
            break;
        case kTriggerUnitIdleOrAttackingDefenselessBuilding:
            if (goal == NULL) {
                is = true;
            } else if (goal->mKind == kGoalAttackUnit) {
                EEUGAttackUnit *attack = (EEUGAttackUnit *)goal;
                is = attack->mTargetUnit->mClass->Slot54() && attack->mTargetUnit->mUpgrade->mAttack == 0.0f;
            }
            break;
        case kTriggerOwnerIsComputer:
            is = unit->GetPlayer()->mComputerPlayer != NULL;
            break;
        case kTriggerOwnerIsHuman:
            is = unit->GetPlayer()->mHumanPlayer != NULL;
            break;
        case kTriggerGoalIsUnit:
            is = goal != NULL && goal->mKind == kGoalAttackUnit;
            break;
        case kTriggerGoalIsLocation:
            is = goal != NULL && goal->mKind == kGoalLocation;
            break;
        case kTriggerTakingLightDamage:
            is = unit->mUnknown29c > unit->mHitPoints;
            break;
        case kTriggerEnemyUnitInLOS:
            is = FUN_0062f730(unit);
            break;
        case kTriggerUnitHasGoal:
            is = goal != NULL;
            break;
        case kTriggerGoalIsCalamity:
            is = goal != NULL && goal->mKind == kGoalCastCalamity;
            break;
        case kTriggerGoalIsExplore:
            is = goal != NULL && goal->mKind == kGoalExplore;
            break;
        case kTriggerGoalIsPlayerInitiated:
            is = goal != NULL && goal->mUnknown1c;
            break;
        case kTriggerGoalIsAttackLocation:
            is = goal != NULL && goal->mKind == kGoalAttackGround;
            break;
        case kTriggerDyingAnimationFinished:
            if (unit->mUnknown337) {
                is = true;
            } else {
                U32 animation = unit->mAnimation;
                if (unit->FUN_006178fb()->mFrameCounts[animation] == 1)
                    is = true;
            }
            break;
        case kTriggerOneAndAHalfSecondsElapsed:
            if (goal != NULL) {
                U32 time = gPhysicsThread->mTime;
                is = time - goal->FUN_004c2081() >= 1500;
            }
            break;
        case kTriggerLocationWayOffMap: {
            GE3DPoint place(unit->mTileX + 0.5f, unit->mTileY + 0.5f, unit->mCruiseAltitude);
            float distance = DAT_00917bb0.GetField_0(78);
            is = unit->mModel.GetLocation().DistanceTo(place) > distance;
            break;
        }
        case kTriggerLocationOffMap:
            is = !EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetIsValidTile(UMFloorUnsigned(unit->GetX()), UMFloorUnsigned(unit->GetY()));
            break;
        case kTriggerThreeSecondsElapsed:
            if (goal != NULL) {
                U32 time = gPhysicsThread->mTime;
                is = time - goal->FUN_004c2081() >= 3000;
            }
            break;
        case kTriggerTwoSecondsElapsed:
            if (goal != NULL) {
                U32 time = gPhysicsThread->mTime;
                is = time - goal->FUN_004c2081() >= 2000;
            }
            break;
        case kTriggerOneSecondElapsed:
            if (goal != NULL) {
                U32 time = gPhysicsThread->mTime;
                is = time - goal->FUN_004c2081() >= 1000;
            }
            break;
        case kTriggerResourceDepleted:
        case kTriggerResourcesRottedAway:
            is = unit->mResourceAmount == 0;
            break;
        case kTriggerNextWaypointRetrieved:
            if (unit->mWaypoints.size() > 0) {
                if (unit->mWaypoints.size() == 1)
                    unit->FUN_005eb119();
                is = true;
                break;
            }
            unit->FUN_005eb119();
            // fall through
        case kTriggerNextPatrolPointRetrieved:
            is = (S32)unit->mWaypoints.size() > 0;
            break;
        case kTriggerArrivedAtMoveWaypoint:
            is = unit->mUnknown33f;
            if (is)
                unit->SetCollisionState(0);
            break;
        case kTriggerObstacleDetected:
            if (unit->mUnknown20c == NULL) {
                U32 time = URound(gPhysicsThread->FUN_005531a8(0.75f, 1.25f) * DAT_008abc7c);
                if (unit->mClass->mField_3b0 && unit->mVelocity > 0.0f && goal != NULL && goal->mKind == kGoalAttackUnit)
                    time = URound(time * DAT_00832064);
                else if (unit->mClass->GetIsCitizen() && unit->mVelocity > 0.0f && goal != NULL && goal->mKind == kGoalBuildRepair)
                    time = URound(time * DAT_00832068);
                if (unit->mCollisionResolutionCount > (KEPT)time) {
                    unit->mCollisionResolutionCount = 0.0f;
                    is = true;
                }
            } else {
                is = true;
            }
            break;
        case kTriggerCanIMove:
            is = unit->FUN_0046123f() > 0.1f;
            break;
        case kTriggerMovePreparationComplete:
            is = unit->mUnknown33e && (S32)unit->mWaypoints.size() > 0;
            break;
        case kTriggerUnitRottedAway:
            is = unit->mRottingAwayTime == 0;
            break;
        case kTriggerNoMoreWaypoints:
            is = unit->mWaypoints.size() == 0;
            if (is) {
                if (!DAT_00917d00.FUN_004a14ce(unit) || !DAT_00917d00.FUN_004a151c(unit)) {
                    unit->FUN_005eb119();
                    is = unit->mWaypoints.size() == 0;
                }
                if (is)
                    unit->SetCollisionState(0);
            }
            break;
        case kTriggerIsBaby:
            is = unit->mGrowthRate < 1.0f;
            break;
        case kTriggerHealSearchTimeElapsed:
            is = mField_398 != 0.0f && unit->mUnknown22c == 0.0f;
            break;
        case kTriggerGoalIsNotAttack: {
            unsigned char kind = goal != NULL ? goal->mKind : 0;
            is = kind != kGoalAttackUnit && kind != kGoalAttackGround;
            break;
        }
        case kTriggerOneWaypointRemaining:
            is = unit->mWaypoints.size() == 1 && DAT_00917d00.FUN_004a151c(unit);
            break;
        case kTriggerShouldMoveToNextAutoWaypoint:
            if (goal != NULL) {
                is = unit->FUN_005f0844();
            }
            break;
        case kTriggerSafeLocationFound:
            is = goal != NULL && goal->mKind == kGoalLocation;
            break;
        case kTriggerGoalIsPatrol:
            is = goal != NULL && goal->mKind == kGoalPatrol;
            break;
        case kTriggerIsAdult:
            is = unit->mGrowthRate >= 1.0f;
            break;
        case kTriggerCanISeeEnemy:
            if (!unit->mBehavior->mField_6e && !FUN_0061c251(unit))
                break;
            // fall through
        case kTriggerEnemyUnitSpotted:
            is = FUN_0061ac11(unit, goal);
            break;
        case kTriggerShouldIRetaliate:
            if (unit->mUnknown1dc != NULL) {
                EEComplexUnit *attacker = unit->FUN_005f1214();
                if (attacker != NULL && (unit->mBehavior->mField_6e || FUN_0061c251(unit))
                    && (goal == NULL || !goal->mUnknown1c)) {
                    EEUnitClass *attackerClass = attacker->mClass;
                    S32 ammo = unit->mClass->mAmmoType;
                    S32 family = attackerClass->mFamily;
                    if (attackerClass->FUN_00605664() && DAT_008d200c[family][ammo] != 0.0f) {
                        if (goal != NULL) {
                            if (goal->mKind != kGoalAttackUnit)
                                break;
                            EEUGAttackUnit *attack = (EEUGAttackUnit *)goal;
                            if (!attack->mTargetUnit->mClass->Slot54() || attack->mTargetUnit->mUpgrade->mAttack != 0.0f)
                                break;
                        }
                        bool isWithin;
                        if (unit->GetPlayer()->mComputerPlayer != NULL)
                            isWithin = unit->GetIsWithin(attacker, unit->GetPlayer()->mComputerPlayer->mAttackResponseRange);
                        else
                            isWithin = unit->GetIsWithin(attacker, DAT_008cfa80[48].c);
                        is = isWithin && unit->FUN_005ecad0(attacker);
                    }
                }
            }
            break;
        case kTriggerShouldIRun:
            if (!unit->mBehavior->mField_70 || FUN_0061c251(unit) || unit->mUnknown1dc == NULL || unit->FUN_005f1214() == NULL)
                break;
            // fall through
        case kTriggerGoalIsNotPlayerInitiated:
            is = goal == NULL || !goal->mUnknown1c;
            break;
        case kTriggerHasParentalVengance:
            is = unit->mUnknown200 != NULL && unit->mUnknown200->mUnknowna4->mField_bb && unit->mClass->mAttack > 0;
            break;
        case kTriggerHasGroupFlee:
            is = unit->mUnknown200 != NULL && unit->mUnknown200->mUnknowna4->mField_bd;
            break;
        case kTriggerHasGroupAttack:
            is = unit->mUnknown200 != NULL && unit->mUnknown200->mUnknowna4->mField_bc;
            break;
#ifdef PORT
        case kTriggerGoalIsNotCalamity:
            is = goal != NULL && goal->mKind != kGoalCastCalamity;
            break;
        case kTriggerAmmoExhausted:
            is = unit->mAmmunition == 0 && mField_218;
            break;
        case kTriggerCargoIsEmpty:
            is = unit->GetCargo().empty();
            break;
        case kTriggerAttackerInWeaponRange:
            is = unit->mUnknown1dc != NULL && unit->FUN_005f0ce8(unit->mUnknown1dc) && unit->mUnknown340;
            break;
        case kTriggerLocationInSpace: {
            const RTSTile *tile = EEWorld::DAT_00918300.GetMap()->GetTile(UMFloor(unit->GetX()), UMFloor(unit->GetY()));
            is = tile != NULL && tile->mTerrainType == kTerrainSpace;
            break;
        }
        case kTriggerUnitHitSpace:
            is = unit->mTile != NULL && unit->mTile->mTerrainType == kTerrainSpace && unit->mModel.GetLocation().GetZ() <= 0.0f;
            break;
        case kTriggerReachedBottomOfSpace:
            is = unit->mModel.GetLocation().GetZ() <= -kSpaceDepth;
            break;
#endif
        case kTriggerAlwaysTrue:
            is = true;
            break;
        }
        if (is)
            result = 1;
        return result;
    }
    return goal != unit->mCurrentGoal ? 2 : 1;
}

bool EEUnitClass::FUN_0061c251(EEComplexUnit *unit)
{
    std::deque<EEUnitGoal *>::iterator it = unit->FUN_005f3473(0).begin();
    std::deque<EEUnitGoal *>::iterator end = unit->FUN_005f3473(0).end();
    bool is = false;

    for (; it != end && !is; ++it) {
        EEUnitGoal *goal = *it;
        is = goal != NULL && goal->mKind == kGoalLocation && !((EEUGLocation *)goal)->mIsForcedMove;
    }
    return is;
}
