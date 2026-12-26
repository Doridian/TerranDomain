#define U2DPOINT_INLINE     // the inline constructor of U2DPoint
#include "EEUCAirAnimal.h"

#include "../lle/GETransformation.h"
#include "../lle/SESoundManager.h"
#include "../lle/U2DPoint.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPhysics.h"
#include "EEPMAirAnimal.h"
#include "EEPhysicsModel.h"
#include "EESoundObject.h"
#include "EEUnitGoal.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#include <math.h>

const float kHighest = 12.0f;
const float kTurnMargin = 2.0f;             // how much wider than its turn what it looks at is
const float kSoundSlowness = 0.05f;         // one over the speed of sound, in tiles a second
const float kSoundSlownessSquared = 0.0025f;
const S32 kResourceTime = 4000;             // ms until what's left of it is one less

// Whether a number is about nothing (our name)
#define IS_NOTHING(number) ((number) >= kLeast && (number) <= kMost)
const float kLeast = -0.0001f;
const float kMost = 0.0001f;

bool EEUCAirAnimal::Slot10()
{
    return false;
}

void EEUCAirAnimal::FUN_00608392(GE3DPoint &point)
{
}

// How high it flies on its way to a place: over all that's between, or where
// it turns
float EEUCAirAnimal::FUN_00605655(EEComplexUnit *unit, GE3DPoint &point)
{
    GE3DPoint from(0.0f, 0.0f, 0.0f);
    GEVector side(0.0f, 0.0f, 0.0f);
    GEVector turned(0.0f, 0.0f, 0.0f);
    std::vector<U2DPoint<S32> > tiles;
    std::vector<U2DPoint<S32> >::iterator i;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnitClassUpgrade *upgrade = unit->mUpgrade;
    float height;
    float above;
    float radius;

    unit->mModel.GetLocation().GetPosition(from);
    height = point.GetZ();
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_004039ac(UMFloor(point.GetX()), UMFloor(point.GetY()));
    if (tile != NULL && tile->GetHeight() >= 0.0f)
        above = height - tile->GetHeight();
    else
        above = height;
    U32 order = unit->mCurrentPhysicsOrder;
    if (order != 0 && order != 1)
        FUN_0063379d(UMFloor(from.GetX()), UMFloor(from.GetY()), UMFloor(point.GetX()), UMFloor(point.GetY()), tiles,
                     true, false);
    else {
        radius = upgrade->GetSpeed() / upgrade->GetMaxAngularVelocity();
        if (order != 0)
            side.SetX(-radius);
        else
            side.SetX(radius);
        unit->mModel.GetLocation().Apply(side, turned);
        from += turned;
        FUN_00635288(from, radius + kTurnMargin, tiles);
    }
    for (i = tiles.begin(); i != tiles.end(); ++i) {
        U32 x = i->GetX();
        U32 y = i->GetY();
        if (map->GetTile(x, y) != NULL) {
            GETerrainMesh &mesh = map->GetTerrainMesh();
            float ground;
            ground = mesh.GetZ(x, y) + above;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x + 1, y) + above;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x, y + 1) + above;
            if (ground > height)
                height = ground;
            ground = mesh.GetZ(x + 1, y + 1) + above;
            if (ground > height)
                height = ground;
        }
    }
    if (height > kHighest)
        height = kHighest;
    return height;
}

// Higher as it comes and lower as it goes
void EEUCAirAnimal::FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch)
{
    GE3DPoint here(0.0f, 0.0f, 0.0f);
    GE3DPoint ears(EEWorld::DAT_00918300.mUnknown1c.GetX(), EEWorld::DAT_00918300.mUnknown1c.GetY(),
                   EEWorld::DAT_00918300.mUnknown1c.GetZ());
    EEComplexUnit *complexUnit = unit->mComplexUnit;
    float velocity = complexUnit->mVelocity;
    GEVector forward(0.0f, velocity, 0.0f);
    GEVector way(0.0f, 0.0f, 0.0f);
    GEVector toEars(0.0f, 0.0f, 0.0f);

    EEUnitClass::FUN_0061e737(unit, sound, volume, pan, pitch);
    if (*volume > 0.0f && velocity > 0.0f) {
        here.SetX(complexUnit->GetX());
        here.SetY(complexUnit->GetY());
        here.SetZ(complexUnit->mModel.GetLocation().GetZ());
        toEars.SetX(ears.GetX() - here.GetX());
        toEars.SetY(ears.GetY() - here.GetY());
        toEars.SetZ(ears.GetZ() - here.GetZ());
        if (IS_NOTHING(toEars.GetX()) && IS_NOTHING(toEars.GetY()) && IS_NOTHING(toEars.GetZ())) {
            toEars.SetX(0.0f);
            toEars.SetY(0.0f);
            toEars.SetZ(0.0f);
        } else
            toEars.Normalize();
        complexUnit->mModel.GetLocation().Apply(forward, way);
        here += way;
        if (IS_NOTHING(way.GetX()) && IS_NOTHING(way.GetY()) && IS_NOTHING(way.GetZ())) {
            way.SetX(0.0f);
            way.SetY(0.0f);
            way.SetZ(0.0f);
        } else
            way.Normalize();
        float along = toEars.DotProduct(way);
        float speed = forward.GetY() * kSoundSlowness;
        *pitch = (float)sqrt(1.0f - forward.GetY() * forward.GetY() * kSoundSlownessSquared)
            / (1.0f - (speed + along) / (1.0f - speed * along) * speed);
    }
}

void EEUCAirAnimal::FUN_0061ad41(EEComplexUnit *unit)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint from(unit->GetX(), unit->GetY(), unit->mModel.GetLocation().GetZ());
    EEUnitGoal *goal = unit->mCurrentGoal;
    EEUnit *target;
    float volume;
    float pan;
    float pitch;

    switch (unit->GetState()) {
    case kStateTaxi:
    case kStateClimb:
    case kStateFly:
    case kStateDescend:
    case kStateBrake:
        unit->SetPhysicsAction(0);
        unit->SetPhysicsOrder(5);
        unit->SetUnknown33f(false);
        unit->SetUnknown220(0.0f);
        break;
    case kStateCircle:
        unit->SetPhysicsAction(0);
        unit->SetUnknown33f(false);
        unit->SetUnknown220(0.0f);
        if (goal != NULL && goal->mKind != kGoalExplore)
            unit->FUN_005eae25(0);
        if (gPhysicsThread->FUN_004446a5() < 0.5f)
            unit->SetPhysicsOrder(0);
        else
            unit->SetPhysicsOrder(1);
        unit->SetCruiseAltitude(FUN_00605655(unit, from));
        break;
    case kStateContinueToTaxi:
    case kStateContinueToClimb:
    case kStateContinueToFly:
    case kStateContinueToDescend:
    case kStateContinueToBrake:
    case kStateContinueToWaitForLandingClearance:
        unit->SetPhysicsOrder(5);
        unit->FUN_005edcf4();
        break;
    case kStateLand:
    case kStateRecalculateLanding:
        unit->SetPhysicsAction(0);
        unit->SetPhysicsOrder(5);
        unit->FUN_005efd6d(13, -1, false);
        if (unit->FUN_005ec69d(from) == 0)
            unit->SetCruiseAltitude(FUN_00605655(unit, from));
        break;
    case kStateTakeoff:
        unit->SetPhysicsOrder(5);
        FUN_005fa38d(unit);
        unit->SetFlightTime(unit->mUpgrade->mFlightTime);
        unit->SetAmmunition(mAmmunition);
        unit->FUN_005efd6d(13, -1, false);
        if (unit->FUN_005ec69d(from) == 0)
            unit->SetCruiseAltitude(FUN_00605655(unit, from));
        break;
    case kStateDying: {
        EESoundObject *sound = unit->mUpgrade->mField_164;
        if (sound != NULL) {
            FUN_0061e737(unit, sound, &volume, &pan, &pitch);
            gSoundManager->Play(sound->GetSound(), volume, pan, pitch, sound->IsLooping(), NULL);
        }
        unit->SetPhysicsAction(2);
        unit->FUN_005efd6d(4, -1, false);
        unit->FUN_005e9770();
        EEPMAirAnimal *model = dynamic_cast<EEPMAirAnimal *>(mPhysicsModel);
        unit->SetUnknown220(model->FUN_0055108f(unit, unit->mAngularVelocity.GetYaw()));
        unit->SetAngularVelocity(GEOrientation(unit->mAngularVelocity.GetYaw(), unit->mAngularVelocity.GetPitch(),
                                               unit->mAngularVelocity.GetYaw()));
        break;
    }
    case kStatePrepareToMove:
        unit->SetPhysicsAction(0);
        unit->SetPhysicsOrder(5);
        unit->FUN_005e9770();
        if (goal->mKind == kGoalAttackUnit) {
            FUN_00633413(unit, target, location, NULL);
            if (FUN_00633541(unit, target) > unit->mUpgrade->GetRange() * unit->mUpgrade->GetRange())
                goal->FUN_006283f8(unit, location);
        } else
            goal->FUN_006283f8(unit, location);
        if (goal->mKind == kGoalExplore)
            location.SetZ(mField_1d4);
        FUN_00621277(unit, from, location, true);
        unit->FUN_005efd6d(13, -1, false);
        if (unit->FUN_005ec69d(from) == 0)
            unit->SetCruiseAltitude(FUN_00605655(unit, from));
        break;
    case kStateResourcesRotting:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    default:
        EEUnitClass::FUN_0061ad41(unit);
        break;
    }
}

void EEUCAirAnimal::FUN_0062113b(EEComplexUnit *unit)
{
    EEUnitClass::FUN_0062113b(unit);
    unit->SetCruiseAltitude(0.0f);
}

// Whether it's at its waypoint
bool EEUCAirAnimal::FUN_006213d8(EEComplexUnit *unit, float distance)
{
    GE3DPoint waypoint(0.0f, 0.0f, 0.0f);
    U32 count = unit->mWaypoints.size();
    GE3DPoint here(unit->GetX(), unit->GetY(), 0.0f);

    unit->FUN_005ec69d(waypoint);
    waypoint.SetZ(0.0f);
    if (unit->GetState() == kStateBrake && count <= 1 && mField_344 != 2)
        return distance == 0.0f;
    return waypoint.DistanceToSquared(here) <= 0.25f;
}

S32 EEUCAirAnimal::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    GE3DPoint here;
    here.SetZ(unit->mModel.GetLocation().GetZ());
    U32 count = unit->mWaypoints.size();
    GE3DPoint waypoint(0.0f, 0.0f, 0.0f);
    S32 result = 0;
    bool isTrue = false;
    float rise = 0.0f;
    float ground = 0.0f;
    S32 x;
    S32 y;

    if (unit->FUN_005ec69d(waypoint) == 0) {
        rise = waypoint.GetZ() - here.GetZ();
        RTSTile *tile =
            EEWorld::DAT_00918300.GetMap()->FUN_004039ac(UMFloor(waypoint.GetX()), UMFloor(waypoint.GetY()));
        if (tile == NULL)
            tile = EEWorld::DAT_00918300.GetMap()->FUN_005185ca(waypoint, x, y);
        ground = tile->mHeight;
        if (ground < 0.0f)
            ground = 0.0f;
    }
    switch (trigger) {
    case kTriggerDyingAnimationFinished:
        isTrue = unit->mVelocity == 0.0f;
        break;
    case kTriggerMovePreparationComplete:
        isTrue = (S32)unit->mWaypoints.size() > 0;
        break;
    case kTriggerWaypointOnGround:
        isTrue = unit->mUnknown33f && count > 0 && waypoint.GetZ() == ground;
        break;
    case kTriggerWaypointInAir:
        isTrue = unit->mUnknown33f && count > 0 && waypoint.GetZ() > ground;
        break;
    case kTriggerWaypointIsHigherElevation:
        isTrue = unit->mUnknown33f && count > 0 && rise > 0.0f;
        break;
    case kTriggerWaypointIsSameElevation:
        if (unit->mClass->mField_344 != 2)
            isTrue = unit->mUnknown33f && count > 0 && rise == 0.0f;
        else
            isTrue = count <= 1;
        break;
    case kTriggerWaypointIsLowerElevation:
        if (unit->mClass->mField_344 != 2)
            isTrue = unit->mUnknown33f && count > 0 && rise < 0.0f;
        else
            isTrue = count > 0;
        break;
    default:
        result = EEUnitClass::FUN_0061b677(unit, trigger);
        break;
    }
    if (isTrue)
        result = 1;
    return result;
}

void EEUCAirAnimal::FUN_00604e69(EEComplexUnit *unit)
{
    U32 state = unit->GetState();
    S32 time = unit->mFlightTime;
    U32 order = unit->mCurrentPhysicsOrder;

    if (unit->GetState() != kStateIdle) {
        S32 left = time - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        if (!EEWorld::DAT_00918300.mUnknownba0)
            unit->SetFlightTime(left);
        if (state != kStateCircle && state != kStateWaitForLandingClearance
            && state != kStateCircleAirtrafficController) {
            U32 next = FUN_005fd12f(unit);
            if (order == 5) {
                if (next != 5)
                    unit->SetPhysicsOrder(next);
            } else if (next == 5)
                unit->SetPhysicsOrder(5);
            else if (order != next && (time / 1000 > left / 1000 || left / 1000 == 0))
                unit->SetPhysicsOrder(next);
        }
    }
    if (mPhysicsModel != NULL && unit->mTileX != kOffTheMap)
        mPhysicsModel->FUN_00549f82(unit);
    FUN_0062462b(unit);
    FUN_00625904(unit);
    switch (unit->GetState()) {
    case kStateResourcesRotting: {
        S32 passed = gPhysicsThread->mTickMilliseconds + unit->mRottingAwayTime;
        if (passed > kResourceTime) {
            S32 amount = unit->mResourceAmount - passed / kResourceTime;
            if (amount < 0)
                amount = 0;
            unit->SetResourceAmount(amount);
            passed %= kResourceTime;
        }
        unit->SetRottingAwayTime(passed);
        break;
    }
    case kStateUnitRotting: {
        S32 left = unit->mRottingAwayTime - gPhysicsThread->mTickMilliseconds;
        if (left < 0)
            left = 0;
        unit->SetRottingAwayTime(left);
        break;
    }
    }
}
