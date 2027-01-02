#include "EEUCBuilding.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEOrientation.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "Class_0052aa81.h"
#include "EEAirTrafficControl.h"
#include "EECCVolcano.h"
#include "EECalamityClass.h"
#include "EECalamityManager.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGoalQueueContainer.h"
#include "EEGraphicEffect.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPhysicsModel.h"
#include "EEPlayer.h"
#include "EEUGAttackGround.h"
#include "EEUGAttackUnit.h"
#include "EEUGExplore.h"
#include "EEUGLocation.h"
#include "EEUGUnloadTransport.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "EEGameVariant.h"
#include "EETechTreeUpgrades.h"
#include "UnitClassRows.h"
#include "EEAIContinent.h"
#include "EEAIContinentManager.h"
#ifdef PORT
#include "../common/Edition.h"
#include "../aoc/Calamities.h"
#include "../aoc/Paratroopers.h"
#include "../aoc/SpacePlaces.h"
#endif
#endif

#define EE_VERIFY(line, condition) \
    ES_VERIFY_AT("C:\\sssi development\\Empire Earth\\Units\\EEUCBuilding.cpp", line, condition)

#define kPi 3.1415927f
#define kPiQuarter 0.7853982f
#define kPiThreeQuarters 2.3561945f

const float kAboveGround = 0.001f;
const U32 kUnitDock = 36;
const U32 kUnitNavalYard = 65;
const U32 kUnitCameraObject = 359;              // it isn't put above it
const U32 kUnitEnterpriseCarrier = 126;              // what's in it goes by the first queue
void EEUCBuilding::FUN_00608392(GE3DPoint &point)
{
    if (mIndex == kUnitDock || mIndex == kUnitNavalYard)
        point.SetZ(0.0f);
    else
        point.SetZ(point.GetZ() + kAboveGround);
}

bool EEUCBuilding::FUN_00600a5c(EEComplexUnit *unit)
{
    bool result = false;
    U32 count = unit->FUN_0042e347();

    for (U32 i = 0; !result && i < count; i++) {
        EEComplexUnit *plane = At(unit->mUnknown6c, i);
        if (plane->mHitPoints != plane->mUpgrade->mHitPoints)
            continue;
        bool isWanted = false;
        if (plane->GetPlayer()->Slot74()) {
            // the queue for its kind
            S32 family = plane->mClass->mFamily;
#ifdef PORT
            if (family == 5 || (IsConquest() && family == 57)) {        // space fighters
#else
            if (family == 5) {
#endif
                if (!unit->GetGoalQueue(1).FUN_005f5b1c() && unit->FUN_005e154f(1) != NULL)
                    isWanted = true;
#ifdef PORT
            } else if (IsParatrooperPlane(plane->mClass)) {
                if (!unit->GetGoalQueue(kParatrooperQueue).FUN_005f5b1c() && unit->FUN_005e154f(kParatrooperQueue) != NULL)
                    isWanted = true;
#endif
            } else if (family == 20) {
                if (!unit->GetGoalQueue(2).FUN_005f5b1c() && unit->FUN_005e154f(2) != NULL)
                    isWanted = true;
            } else {
                if (!unit->GetGoalQueue(3).FUN_005f5b1c() && unit->FUN_005e154f(3) != NULL)
                    isWanted = true;
            }
        }
        if (isWanted || plane->mCurrentGoal != NULL) {
            unit->SetUnknown294(plane->mUnitID);
            result = true;
            if (plane->mCurrentGoal != NULL && plane->GetPlayer()->Slot74() && !plane->mUnknown341) {
                plane->GetGoalQueue(0).FUN_005f5ac9();
                plane->FUN_005efc7c();
                plane->FUN_005efc8e();
            }
        }
        if (plane->FUN_005f3473(1).size() > 0) {
            EEUnitGoal *goal = At(plane->mGoalQueues, 1).FUN_005f3434();
            EEUGExplore *explore = dynamic_cast<EEUGExplore *>(goal);
            if (goal != NULL) {
                plane->GetGoalQueue(0).FUN_005f5ac9();
                unit->SetUnknown294(plane->mUnitID);
                if (explore != NULL) {
                    plane->FUN_005efcf0(kStateFindUnexploredArea);
                    plane->mClass->FUN_0061ad41(plane);
                }
                result = true;
            }
        }
    }
    return result;
}

bool EEUCBuilding::FUN_00600c6c(EEComplexUnit *unit)
{
    EECCVolcano *theVolcanoClass = NULL;
    GE3DPoint location;
    GE3DPoint target;

    EE_VERIFY(187, EECalamityManager::Instance()->FindCalamityClass(keectVolcano, theVolcanoClass));
    unit->FUN_00616b0c(location);
    theVolcanoClass->FUN_004adb20(location, target);
    unit->FUN_005f05bd(new EEUGAttackGround(target, false), false, 0);
    return true;
}

EEUnit *EEUCBuilding::FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after)
{
    GETransformation location = transformation;

    if (mIndex == kUnitDock || mIndex == kUnitNavalYard)
        location.SetPosition(location.GetX(), location.GetY(), 0.0f);
    else if (mIndex != kUnitCameraObject)
        location.SetZ(location.GetZ() + kAboveGround);
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

EEUnit *EEUCBuilding::FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after)
{
    GE3DPoint point;
    GE3DPoint ground;
    GETransformation location;

    if (mIndex == kUnitDock || mIndex == kUnitNavalYard)
        location.SetPosition(x + 0.5f, y + 0.5f, 0.0f);
    else if (EEWorld::DAT_00918300.GetMap()->GetTile(x, y) != NULL) {
        point.SetX(x + 0.5f);
        point.SetY(y + 0.5f);
        EEWorld::DAT_00918300.GetMap()->FUN_004c0201(point, ground);
        ground.SetZ(ground.GetZ() + kAboveGround);
        location.SetPosition(ground);
    } else {
        location.SetPosition(-10000.0f, -10000.0f, location.GetZ());
    }
    return EEUnitClass::FUN_0061eb9d(location, player, isPreloading, after);
}

S32 EEUCBuilding::FUN_00600e64(S32 x, S32 y)
{
    S32 result = 2;
    GEVector direction(0.0f, 0.0f, 0.0f);
    KEPT fromX = (KEPT)x;
    float fromY = (KEPT)y;
    S32 size = EEWorld::DAT_00918300.GetMap()->mSize;
    S32 middle = size / 2;
    float half = size * 0.5f;
#ifdef PORT
    S32 middleY = middle;
    float halfY = half;
    EEAIContinent *continent = IsConquest() && DAT_00917bc8.HasSpace() ? DAT_00917bc8.FUN_0041c537(x, y) : NULL;

    if (continent != NULL) {                    // its planet's. aoc:0060ebda
        middle = continent->mHull.GetCenter().GetX();
        middleY = continent->mHull.GetCenter().GetY();
        half = (float)middle;
        halfY = (float)middleY;
    }
#else
#define middleY middle
#define halfY half
#endif

    if (x != middle || y != middleY) {
        direction.SetX(half - fromX);
        direction.SetY(halfY - fromY);
        direction.SetZ(0.0f);
        direction.Normalize();
        KEPT angle = UMArcTan2(-direction.GetX(), direction.GetY());
        if (angle <= kPiQuarter && angle >= -kPiQuarter)
            result = 0;
        else if (angle <= -kPiQuarter && angle >= -kPiThreeQuarters)
            result = 2;
        else if (angle <= kPiThreeQuarters && angle >= kPiQuarter)
            result = 3;
        else
            result = 1;
    }
    return result;
}

S32 EEUCBuilding::FUN_00600f4c(EEUnit *unit)
{
    return FUN_00600e64(unit->GetTileX(), unit->GetTileY());
}

EEUnit *EEUCBuilding::FUN_00600f60(EEUnit *unit)
{
    std::vector<U2DPoint<S32> > tiles;
    EEUnit *found = NULL;
    EEMap *map = EEWorld::DAT_00918300.GetMap();

    for (U32 distance = 1; found == NULL; distance++) {
        if (distance >= 20)
            break;
        FUN_00633338(unit->mTileX, unit->mTileY, distance, tiles);
        for (std::vector<U2DPoint<S32> >::iterator i = tiles.begin(); found == NULL && i != tiles.end(); ++i) {
            RTSTile *tile = map->GetTile(i->GetX(), i->GetY());
            if (tile != NULL) {
                for (RTSTileUnit *link = tile->mFirstUnit; link != NULL; link = link->mNext) {
                    EEUnit *other = (EEUnit *)link->mUnit;
                    if (other != NULL && other->mClass->Slot54() && other->mHitPoints > 0
                        && EEUUGetIsUnitClassTargetable(other->mClass)) {
                        found = other;
                        break;
                    }
                }
            }
        }
    }
    return found;
}

void EEUCBuilding::FUN_00620a1c(EEUnit *unit, std::vector<U2DPoint<S32> > *tiles, bool isPastWalls, bool add)
{
    float left = 0.0f;
    float bottom = 0.0f;
    float top = 0.0f;
    float right = 0.0f;

    if (!add)
        tiles->clear();
    if (mIndex == kUnitAirport) {
        // it's of four parts in a row
        EEComplexUnit *first = unit->mComplexUnit;
        while (first->mUnknown1cc != NULL)
            first = first->mUnknown1cc;
        S32 size = first->mClass->mField_194;
        S32 x = first->mTileX;
        S32 y = first->mTileY;
        switch (FUN_00600e64(x, y)) {
        case 0:
            left = (KEPT)x;
            right = (KEPT)(x + size);
            top = (KEPT)y;
            bottom = (KEPT)(y + size * 4);
            break;
        case 1:
            left = (KEPT)x;
            right = (KEPT)(x + size);
            top = (KEPT)(y - size * 3);
            bottom = (KEPT)(y + size);
            break;
        case 2:
            left = (KEPT)x;
            right = (KEPT)(x + size * 4);
            top = (KEPT)y;
            bottom = (KEPT)(y + size);
            break;
        case 3:
            left = (KEPT)(x - size * 3);
            right = (KEPT)(x + size);
            top = (KEPT)y;
            bottom = (KEPT)(y + size);
            break;
        }
        FUN_00630c57(isPastWalls, UMFloor(left), UMFloor(top), UMFloor(right - left), -UMFloor(top - bottom), *tiles, add);
    } else
        EEUnitClass::FUN_00620a1c(unit, tiles, isPastWalls, add);
}

void EEUCBuilding::FUN_0061ad41(EEComplexUnit *unit)
{
    EEComplexUnit *plane;

    switch (unit->GetState()) {
    case kStateTrackEnemyUnit:
        break;
    case kStateSearchForSecondaryTarget: {
        EEUGAttackUnit *goal = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
        if (goal != NULL && goal->mTargetUnit != NULL) {
            EEUnit *target = FUN_00600f60(goal->mTargetUnit);
            if (target != NULL)
                goal->FUN_0060b544(target);
        }
        break;
    }
    case kStateDying:
        unit->SetResourceAmount(0);
        if (unit->mUnknown1d0 != NULL) {
            unit->mUnknown1d0->FUN_005efcf0(kStateDying);
            unit->mUnknown1d0->mClass->FUN_0061ad41(unit->mUnknown1d0);
        }
        EEUnitClass::FUN_0061ad41(unit);
        break;
    case kStateResourcesRotting:
        unit->SetResourceAmount(0);
        EEUnitClass::FUN_0061ad41(unit);
        break;
    case kStateAirportOpen:
        unit->SetUnknown294(-1);
        break;
    case kStateWaitForTakeoffClearance:
        if (unit->mUnknown294 != -1) {
            plane = unit->FUN_005ec40d(unit->mUnknown294);
            if (plane != NULL)
                plane->GetPlayer()->GetAirTrafficControl(plane->mClass->mField_344)->FUN_005428fb(unit, plane, 0);
        }
        break;
    case kStateLaunchNextAirplane:
        FUN_0060147b(unit);
        break;
    case kStatePrepareToMove:
        if (unit->mClass->mField_224 != 15)
            break;
        // otherwise as any other
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

void EEUCBuilding::FUN_0062113b(EEComplexUnit *unit)
{
    unit->FUN_005eff65(false, true, true);
    EEUnitClass::FUN_0062113b(unit);
    unit->SetResource(mField_198);
    if (unit->mResource != 0)
        unit->SetResourceAmount(mField_19c);
    unit->SetUnknown290(1000);
    if (mIndex == kUnitAirport) {
        GETransformation location = unit->mModel.GetLocation();
        S32 side = FUN_00600f4c(unit);
        unit->SetUnknown26c(side);
        switch (side) {
        case 0:
            location.SetOrientationYPR(0.0f, 0.0f, 0.0f);
            break;
        case 1:
            location.SetOrientationYPR(kPi, 0.0f, 0.0f);
            break;
        case 2:
            location.SetOrientationYPR(-kUMHalfPi, 0.0f, 0.0f);
            break;
        case 3:
            location.SetOrientationYPR(kUMHalfPi, 0.0f, 0.0f);
            break;
        }
        unit->mModel.SetLocation(location);
    }
#ifdef PORT
    if (IsConquest() && mIndex == kUnitNavalYard) {
        unit->SetUnknown26c(SideTowardsWater(unit->GetTileX(), unit->GetTileY()));
    } else if (mIndex == kSpaceDock) {
        GETransformation location = unit->mModel.GetLocation();
        location.SetOrientationYPR(SpaceDockYaw(unit->GetTileX() + 1, unit->GetTileY() + 1), 0.0f, 0.0f);
        unit->mModel.SetLocation(location);
    }
#endif
}

void EEUCBuilding::FUN_006211ec(EEUnit *unit)
{
    FUN_006368f4(unit);
}

void EEUCBuilding::FUN_00621259(EEUnit *unit)
{
    FUN_00636b26(unit);
}

#ifdef PORT
const U32 kNavyYard = 65;                   // The Art of Conquest's seaplanes start there
const S32 kLandsAtNavyYard = 3;             // EEUnitClass::mField_344
#endif

#ifdef PORT
// A plane with paratroopers flies to where the airport's orders lead, and drops them at the last
static EEUnitGoal *DropAt(EEComplexUnit *plane, EEUnitGoal *goal, bool isLast)
{
    GE3DPoint location;

    goal->FUN_0060aaf0(location);
    if (isLast && CanDropParatroopers(UMFloor(location.GetX()), UMFloor(location.GetY())))
        return new EEUGUnloadTransport(plane, UMFloor(location.GetX()), UMFloor(location.GetY()), false);
    return new EEUGLocation(location, false, true, false, 0.0f, false, 0);
}
#endif

void EEUCBuilding::FUN_0060147b(EEComplexUnit *unit)
{
    GEOrientation orientation(0.0f, 0.0f, 0.0f);
    GE3DPoint location;
    GETransformation transformation = unit->mModel.GetLocation();
    S32 id = unit->mUnknown294;
    std::deque<EEUnitGoal *>::iterator i;
    U32 queue = 0;
    float yaw;
    EEComplexUnit *plane;

    if (id == -1)
        return;
    KEPT half = mField_194 * 0.5f;
    location.SetX(unit->mTileX + half);
    location.SetY(unit->mTileY + half);
    location.SetZ(unit->mTile->mHeight);
    if (IsAirportKind(unit->mClass->mField_344)) {
        switch (unit->mUnknown26c) {
        case 0:
            yaw = 0.0f;
            break;
        case 1:
            yaw = kPi;
            break;
        case 2:
            yaw = -kUMHalfPi;
            break;
        default:
            yaw = kUMHalfPi;
            break;
        }
    } else {
        unit->mModel.GetLocation().ConvertToOrientation(orientation);
        yaw = orientation.GetYaw();
        ModelPoints_00570597 *mount = unit->FUN_006178fb()->mWeaponMounts[unit->GetAnimation()];
        plane = unit->FUN_005ec40d(id);
        if (plane != NULL) {
            if (mount != NULL && mount->mPoints.size() != 0) {
                mount->FUN_004daa16(transformation, unit->mUpgrade->mField_e8);
                U32 frame = plane->mModel.GetFrame();
                mount->GetPoint(0)->FUN_004d4ec4(frame, transformation, location);
            }
            plane->mModel.SetScale((location.GetZ() * 0.5f / plane->GetClass()->GetField_1d4() + 0.5f)
                                   * plane->GetUpgrade()->GetField_e8());
        }
    }
#ifdef PORT
    if (unit->mClass->mField_344 == kLandsAtNavyYard) {         // it starts on the water beside it
        location.SetX(location.GetX() - 2.0f * UMCos(kUMHalfPi - yaw));
        location.SetY(location.GetY() + 2.0f * UMCos(yaw));
        location.SetZ(0.0f);
    }
#endif
    transformation.SetPosition(location);
    transformation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    plane = unit->FUN_005ef068(id, transformation);
    plane->SetUnknown188(GEOrientation(yaw, 0.0f, 0.0f));

    EEUnitGoal *goal = NULL;
#ifdef PORT
    bool isEnterprise = unit->mClass->mIndex == kUnitEnterpriseCarrier
        || (IsConquest() && unit->mClass->HoldsPlanes() && unit->mClass->mClassType != kClassBuilding);
#else
    bool isEnterprise = unit->mClass->mIndex == kUnitEnterpriseCarrier;
#endif
    if (plane->FUN_005f3473(1).size() > 0) {
        // its own orders
        for (i = plane->FUN_005f3473(1).begin(); i != plane->FUN_005f3473(1).end(); ++i) {
            EEUnitGoal *copy;
            EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(*i);
            if (attack != NULL) {
                if (attack->FUN_004c209f(plane) && attack->mTargetUnit != NULL && attack->mTargetUnit->mHitPoints > 0)
                    copy = attack->FUN_0060a9cf();
#ifdef PORT                                     // it's gone: the plane goes up and comes back
                else if (attack->mTargetUnit == NULL)
                    copy = new EEUGLocation(location, false, true, false, 0.0f, false, 0);
#endif
                else
                    copy = new EEUGLocation(GE2DPoint((KEPT)attack->mTargetUnit->GetTileX(), (KEPT)attack->mTargetUnit->GetTileY()),
                                            false, true, false, 0.0f, false, 0);
            } else if ((*i)->FUN_004c209f(plane) == true)
                copy = (*i)->FUN_0060a9cf();
            else {
                (*i)->FUN_0060aaf0(location);
                copy = new EEUGLocation(location, false, true, false, 0.0f, false, 0);
            }
            plane->FUN_004412d4(copy, 0);
        }
    } else {
        if (isEnterprise) {
            queue = 1;
            goal = unit->FUN_005e154f(1);
        } else {
            S32 family = plane->mClass->mFamily;
#ifdef PORT
            if (IsConquest() && unit->mClass->mIndex == kNavyYard) {
                queue = 2;
                goal = unit->FUN_005e154f(2);
            } else
#endif
            if (IsPlaneClass(plane->mClass->mClassType)) {
    #ifdef PORT
            if (family == 5 || (IsConquest() && family == 57)) {        // space fighters
#else
            if (family == 5) {
#endif
                    queue = 1;
                    goal = unit->FUN_005e154f(1);
#ifdef PORT
                } else if (IsParatrooperPlane(plane->mClass)) {
                    queue = kParatrooperQueue;
                    goal = unit->FUN_005e154f(queue);
#endif
                } else if (family == 20) {
                    queue = 2;
                    goal = unit->FUN_005e154f(2);
                } else {
                    queue = 3;
                    goal = unit->FUN_005e154f(3);
                }
            }
        }
        if (!plane->GetPlayer()->Slot74() || goal == NULL) {
            if (plane->mCurrentGoal != NULL)
                goal = plane->mCurrentGoal;
        }
        if (goal == NULL)
            goto isWithoutGoal;
#ifdef PORT
        if (!plane->GetPlayer()->Slot74() && IsParatrooperPlane(plane->mClass) && plane->mCurrentGoal != NULL
            && plane->mCurrentGoal->mKind != kGoalUnloadTransport)
            plane->FUN_004412d4(DropAt(plane, plane->mCurrentGoal, true), 0);
#endif
        if (!plane->mUnknown341 && (plane->GetPlayer()->Slot74() || plane->mCurrentGoal == NULL)) {
            // those of the building
            plane->FUN_005e9664(0);
            for (i = At(unit->mGoalQueues, queue).mGoals.begin(); i != At(unit->mGoalQueues, queue).mGoals.end(); ++i) {
                EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(*i);
#ifdef PORT
                if (queue == kParatrooperQueue) {
                    std::deque<EEUnitGoal *>::iterator next = i;
                    plane->FUN_004412d4(DropAt(plane, *i, ++next == At(unit->mGoalQueues, queue).mGoals.end()), 0);
                    continue;
                }
#endif
                if (attack != NULL) {
                    if (attack->FUN_004c209f(plane) && attack->mTargetUnit != NULL && attack->mTargetUnit->mHitPoints > 0)
                        goal = attack->FUN_0060a9cf();
#ifdef PORT
                    else if (attack->mTargetUnit == NULL)
                        goal = new EEUGLocation(location, false, true, false, 0.0f, false, 0);
#endif
                    else
                        goal = new EEUGLocation(GE2DPoint((KEPT)attack->mTargetUnit->GetTileX(), (KEPT)attack->mTargetUnit->GetTileY()),
                                                false, true, false, 0.0f, false, 0);
                } else if (goal->FUN_004c209f(plane) == true)
                    goal = (*i)->FUN_0060a9cf();
                else {
                    goal->FUN_0060aaf0(location);
                    goal = new EEUGLocation(location, false, true, false, 0.0f, false, 0);
                }
                plane->FUN_004412d4(goal, 0);
            }
        }
    }
    plane->FUN_005f0755(unit);
    plane->FUN_005efcf0(kStateTakeoff);
    plane->mClass->FUN_0061ad41(plane);
    goto isDone;
isWithoutGoal:
    // back in it
    unit->FUN_005e8715(plane, false);
    if (plane == NULL)
        return;
    plane->GetPlayer()->GetAirTrafficControl(plane->mClass->mField_344)->FUN_00542b1e(plane);
isDone:
    unit->SetUnknown294(-1);
}

void EEUCBuilding::FUN_00621605(EEPlayer *player)
{
    EEUnitClass::FUN_00621605(player);
}

void EEUCBuilding::FUN_00622544(EEUnit *unit)
{
    FUN_006377b0(unit);
}

void EEUCBuilding::FUN_006225d3(EEUnit *unit)
{
    FUN_0063797d(unit);
}

S32 EEUCBuilding::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;
    bool isTrue = false;
    EEUGAttackUnit *goal;
    EEComplexUnit *plane;
    EEUnit *other;
    S32 id;

    switch ((U32)trigger) {
    case kTriggerDyingAnimationFinished:
        isTrue = unit->mModel.GetLocation().GetZ() < -2.0f;
        break;
    case kTriggerEnemyUnitSpotted:
        if (unit->mUnknown340)
            result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    case kTriggerSecondaryTargetFound:
        goal = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
        isTrue = goal != NULL && goal->mTargetUnit->mHitPoints > 0;
        break;
    case kTriggerAirplaneAvailableToLaunch:
        isTrue = FUN_00600a5c(unit);
        break;
    case kTriggerChooseRandomVolcanoTarget:
        isTrue = FUN_00600c6c(unit);
        break;
    case kTriggerTakeoffClearanceGranted:
        id = unit->mUnknown294;
        if (id != -1) {
            plane = unit->FUN_005ec40d(id);
            if (plane != NULL)
                isTrue = plane->mClearanceGranted;
            else {
                unit->SetUnknown294(-1);
                other = EEWorld::DAT_00918300.GetUnit(id);
                if (other != NULL && other->mComplexUnit != NULL)
                    unit->GetPlayer()->GetAirTrafficControl(unit->mClass->mField_344)->FUN_00543b07(unit, other->mComplexUnit);
            }
        }
        break;
    case kTriggerLaunchedAirplane:
        isTrue = true;
        break;
    case kTriggerNoLaunchRequests:
        isTrue = unit->GetPlayer()->GetAirTrafficControl(unit->mClass->mField_344)->FUN_00543450(unit) == 0
            || unit->mUnknown294 == -1;
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

void EEUCBuilding::FUN_00623dff(EEPlayer *player)
{
    EEUnitClass::FUN_00623dff(player);
}

void EEUCBuilding::FUN_00606844(EEComplexUnit *unit)
{
    if ((mIndex == kUnitDock || mIndex == kUnitNavalYard) && mField_25c != NULL && unit->mHitPoints != 0
        && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}

void EEUCBuilding::FUN_00604e69(EEComplexUnit *unit)
{
#ifdef PORT
    if (mAttack == 0.0f || (IsConquest() && mIndex == kMissileBaseOfPower)) {
#else
    if (mAttack == 0.0f) {
#endif
        if (unit->mCurrentPhysicsAction == 2 && mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
            mPhysicsModel->FUN_00549f82(unit);
        FUN_00624df8(unit);
#ifdef PORT
        if (IsConquest() && mIndex == kCapitol && unit->mUpgrade->mPower > 0)
            unit->RechargePower();
        if (IsConquest() && mIndex == kCapitol)
            ShowCloaking(unit);
#endif
    } else
        FUN_00601c74(unit);
#ifdef PORT
    if (IsConquest())
        FarmByItself(unit);
#endif
}

#ifdef PORT
// The Art of Conquest's robotic farm needs no citizen. aoc:0060fd9d
void EEUCBuilding::FarmByItself(EEComplexUnit *unit)
{
    U32 now = gPhysicsThread->mTime;

    if (mIndex != kRoboticFarm || unit->mUnknown310 > now || !unit->mUnknown340 || unit->mHitPoints <= 0)
        return;
    unit->GetPlayer()->FUN_0042f783(kFood, 1);
    unit->GetPlayer()->mStatistics.FUN_0055dbcf(kStatisticFood, 1);
    unit->SetUnknown310(now + URound(EEWorld::DAT_00918300.FUN_005be772()->GetField_c4() * unit->mUpgrade->mTimes[6]));
}
#endif

void EEUCBuilding::FUN_00601c74(EEComplexUnit *unit)
{
    U32 frame = unit->mModel.GetFrame();

    if (unit->FUN_005f3487() && unit->mHitPoints > 0 && unit->mCurrentPhysicsAction != 2)
        return;
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap) {
        mPhysicsModel->FUN_00549f82(unit);
        unit->FUN_0060086a();
    }
    unit->FUN_005fe930();
    unit->FUN_005fe95c();
    unit->FUN_005fe985();
    S32 passed = FUN_0062462b(unit);
    FUN_00625904(unit);
    switch (unit->GetState()) {
    case kStateAttackEnemyUnit:
    case kStateAttackLocation:
    case kStateTrackEnemyUnit:
    case kStateWaitForReload:
        FUN_0062405b(unit, passed, frame);
        break;
    case kStateUnitRotting: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        break;
    }
    }
}

// The linker keeps one of all the functions with the same code: these are others' too
bool EEUCBuilding::Slot48()
{
    return true;
}

bool EEUCBuilding::Slot54()
{
    return true;
}

bool EEUCBuilding::FUN_0062646d()
{
    return !mIsInSet8a && mIndex != 366;
}

bool EEUCBuilding::FUN_00626487(EEUnit *)
{
    return !mIsInSet8a && mIndex != 366;
}

S32 EEUCBuilding::FUN_006264c1()
{
    return 1;
}
