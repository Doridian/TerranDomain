#include "EEPhysicsModel.h"
#ifdef PORT
#include "../aoc/EEPMSpaceship.h"
#endif

#include "../common/Fixes.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DLine.h"
#include "../lle/GE3DPlane.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEOrientation.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "DbFamily.h"
#include "DbWeaponToHit.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEPMAirAnimal.h"
#include "EEPMAirplane.h"
#include "EEPMBuilding.h"
#include "EEPMHelicopter.h"
#include "EEPMHovercraft.h"
#include "EEPMLand.h"
#include "EEPMMissile.h"
#include "EEPMNaval.h"
#include "EEPMProjectile.h"
#include "EEPMSeaAnimal.h"
#include "EEPMSubmergedNaval.h"
#include "EEUCGate.h"
#include "EEUGAttackUnit.h"
#include "EEUGBuildRepair.h"
#include "EEUGGather.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#define kPi 3.1415927f

static const float kOne = 1.0f;                     // a factor somebody tried
static const float kAlmostHere = 0.25f;             // of another's size
static const float kSameWay = 0.08726647f;          // 5 degrees
static const float kLargeSize = 1.0f;               // from which on units hold each other up
static const float kLeastPushSpeed = 0.005f;        // in a tick
static const float kVisiblePush = 0.03f;            // from which on a unit walks when it is pushed
static const float kNoPush = 0.001f;
static const float kLeastPush = 0.02f;
static const float kEdge = 0.001f;                  // how far from the map's edge a unit stays

const S32 kStone = 3;                               // EEUnit::GetResource
const U32 kTrampling = 2;                           // EEWorld::mField_b7c

// animations
const U32 kAnimationStand = 7;
const U32 kAnimationStand8 = 8;
const U32 kAnimationWalk = 13;

EEPhysicsModel *EEPhysicsModel::DAT_00919bd0[kPhysicsModelCount];
float DAT_008abc70 = 0.5f;                          // how near a large unit has to be to trample one: field_0 of dbworld's row 79

void EEPhysicsModel::FUN_00547f3d()
{
    DAT_00919bd0[kPhysicsModelLand] = new EEPMLand;
    DAT_00919bd0[kPhysicsModelAirplane] = new EEPMAirplane;
    DAT_00919bd0[kPhysicsModelHelicopter] = new EEPMHelicopter;
    DAT_00919bd0[kPhysicsModelHovercraft] = new EEPMHovercraft;
    DAT_00919bd0[kPhysicsModelNaval] = new EEPMNaval;
    DAT_00919bd0[kPhysicsModelSubmergedNaval] = new EEPMSubmergedNaval;
    DAT_00919bd0[kPhysicsModelProjectile] = new EEPMProjectile;
    DAT_00919bd0[kPhysicsModelMissile] = new EEPMMissile;
    DAT_00919bd0[kPhysicsModelBuilding] = new EEPMBuilding;
    DAT_00919bd0[kPhysicsModelSeaAnimal] = new EEPMSeaAnimal;
    DAT_00919bd0[kPhysicsModelAirAnimal] = new EEPMAirAnimal;
#ifdef PORT
    DAT_00919bd0[kPhysicsModelSpaceship] = new EEPMSpaceship;
#endif
    DAT_008abc70 = DAT_00917bb0.GetField_0(79);
}

void EEPhysicsModel::FUN_005480a2(EEComplexUnit *unit, float pitch, float newPitch, float &velocity, float &result)
{
    float time = gPhysicsThread->mUnknown8c;
    float acceleration = unit->FUN_0054a504();
    float most = unit->FUN_0054a4e7();
    KEPT current = unit->mAngularVelocity.GetPitch();
    float left = newPitch - pitch;

    switch (FUN_0054f7c7(unit, current, left)) {
    case kPhysicsKeep:
        break;
    case kPhysicsFaster:
        if (left < 0.0f) {
            current -= acceleration * time;
            if (current < -most)
                current = -most;
        } else {
            current += acceleration * time;
            if (current > most)
                current = most;
        }
        break;
    case kPhysicsSlower:
        if (left < 0.0f) {
            current += kOne * acceleration * time;
            if (current > 0.0f)
                current = 0.0f;
        } else {
            current -= acceleration * time;
            if (current < 0.0f)
                current = 0.0f;
        }
        break;
    default:
        current = 0.0f;
        break;
    }
    velocity = current;
    result = current * time + pitch;
}

void EEPhysicsModel::FUN_005481a6(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float distance,
                                  float &velocity, float &pitch)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;

    unit->GetLocation().Apply(ahead, direction);
    float current = UMArcCos(-direction.GetZ()) - kUMHalfPi;
    if (distance > 0.0f) {
        KEPT wanted = UMArcCos(-(to.GetZ() - from.GetZ()) / distance) - kUMHalfPi;
        FUN_005480a2(unit, current, wanted, velocity, pitch);
    } else {
        velocity = 0.0f;
        pitch = current;
    }
}

void EEPhysicsModel::FUN_00548266(EEComplexUnit *unit, float from, float to, float &left, float &velocity, float &yaw,
                                  bool isSideways)
{
    float time = gPhysicsThread->mUnknown8c;
    EEUnitClass *unitClass = unit->mClass;
    float acceleration = unit->FUN_0054a504();
    float most = unit->FUN_0054a4e7();
    KEPT current = unit->mAngularVelocity.GetYaw();
    KEPT angle;

    if (!isSideways) {
        float side = from;
        angle = to - side;
        if (angle < -kPi)
            angle += kUMTwoPi;
        else if (angle > kPi)
            angle -= kUMTwoPi;
        angle = (float)angle;
    } else {
        KEPT side = unitClass->GetField_b0() + from;
        if (side > kPi)
            side = (float)side - kUMTwoPi;
        else if ((float)side < -kPi)
            side = (float)side + kUMTwoPi;
        else
            side = (float)side;
        angle = to - side;
        if (angle < -kPi)
            angle += kUMTwoPi;
        else if (angle > kPi)
            angle -= kUMTwoPi;
        angle = (float)angle;
        if (unitClass->mField_b8) {
            side += kPi;
            if (side > kPi)
                side -= kUMTwoPi;
            else if (side < -kPi)
                side += kUMTwoPi;
            KEPT other = to - side;
            if (other < -kPi)
                other = (float)other + kUMTwoPi;
            else if ((float)other > kPi)
                other = (float)other - kUMTwoPi;
            other = (float)other;
            if (UMAbs(other) < UMAbs(angle))
                angle = other;
        }
    }
    switch (Slot2c(unit, current, angle)) {
    case kPhysicsKeep:
        break;
    case kPhysicsFaster:
        if (angle < 0.0f) {
            current -= acceleration * time;
            if (current < -most)
                current = -most;
        } else {
            current += acceleration * time;
            if (current > most)
                current = most;
        }
        break;
    case kPhysicsSlower:
        if (current < 0.0f) {
            current += acceleration * time;
            if (current > 0.0f)
                current = 0.0f;
        } else {
            current -= acceleration * time;
            if (current < 0.0f)
                current = 0.0f;
        }
        break;
    default:
        current = 0.0f;
        break;
    }
    KEPT turn = current * time;
    if (angle < 0.0f && turn < angle)
        turn = angle;
    else if (angle > 0.0f && turn > angle)
        turn = angle;
    left = angle;
    velocity = current;
    yaw = (float)turn + from;
}

void EEPhysicsModel::FUN_005484d9(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float &left,
                                  float &velocity, float &yaw, bool isSideways)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    float wanted = UMArcTan2(-(to.GetX() - from.GetX()), to.GetY() - from.GetY());

    unit->GetLocation().Apply(ahead, direction);
    float current = UMArcTan2(-direction.GetX(), direction.GetY());
    FUN_00548266(unit, current, wanted, left, velocity, yaw, isSideways);
}

KEPT EEPhysicsModel::FUN_0054858e(EEComplexUnit *unit, float distance, float angle)
{
    KEPT velocity = unit->mVelocity;
    float most = unit->FUN_0046123f();
    float acceleration = unit->FUN_0054a4ca();
    float time = gPhysicsThread->mUnknown8c;
    S32 waypoints = unit->GetWaypointCount();

    switch (FUN_00548645(unit, distance, angle)) {
    default:
        velocity = 0.0f;
        break;
    case kPhysicsSlower:
        velocity -= kOne * time * acceleration;
        if (velocity < 0.005f)
            velocity = 0.0f;
        break;
    case kPhysicsFaster:
        velocity += time * acceleration;
        if (velocity > most)
            velocity = most;
        else if (waypoints == 1 && velocity > distance)
            velocity = distance;
        break;
    case kPhysicsKeep:
        break;
    }
    return velocity;
}

S32 EEPhysicsModel::FUN_00548645(EEComplexUnit *unit, float distance, float angle)
{
    float time = gPhysicsThread->mUnknown8c;
    float acceleration = unit->FUN_0054a4ca();
    KEPT most = unit->FUN_0046123f();
    float velocity = unit->mVelocity;
    float ahead = distance;
    float slowing = unit->mClass->mField_354;
    S32 result;
    float left;
    float steps = unit->FUN_0054a521() * gPhysicsThread->GetUnknown88() * velocity / kOne;

    KEPT stop = (time * time) * ((steps + 1.0f) * steps * 0.5f) * kOne * acceleration;
    if (stop < 0.0001f)
        stop = 0.0f;
    if (distance > 0.5f)
        ahead = 0.5f;
    KEPT turn = unit->mAngularVelocity.GetYaw() * (ahead * 0.5f) * time;
    if (turn < 0.0f)
        turn = -turn;
    if (angle < -0.7853982f || angle > 0.7853982f) {
        if (velocity * time < turn) {
            if ((acceleration * time + velocity) * time < turn)
                result = kPhysicsFaster;
            else
                result = kPhysicsKeep;
        } else {
            result = kPhysicsSlower;
        }
    } else {
        result = kPhysicsFaster;
    }
    if (unit->GetWaypointCount() > 1)
        unit->FUN_005ec655(left);
    else
        left = distance;
    if (left <= (float)stop)
        result = kPhysicsSlower;
    if (slowing < 1.0f) {
        float slope = EEWorld::DAT_00918300.GetMap()->FUN_0051216a(unit->GetLocation()) * (float)(6.0f / kPi);
        if (slope < 0.0f)
            slope = 0.0f;
        else if (slope > 1.0f)
            slope = 1.0f;
        KEPT most = (1.0f - slope * slowing) * unit->FUN_0046123f();
        if (unit->GetVelocity() > most)
            result = kPhysicsSlower;
    }
    return result;
}

S32 EEPhysicsModel::FUN_0054f7c7(EEComplexUnit *unit, float velocity, float angle)
{
    if (angle < 0.0f)
        angle = -angle;
    if (velocity < 0.0f)
        velocity = -velocity;
    velocity = velocity * gPhysicsThread->GetUnknown88() * unit->FUN_0054a53e();
    KEPT slowing = unit->FUN_0054a504() * (gPhysicsThread->GetUnknown8c() * gPhysicsThread->GetUnknown8c());
    KEPT ticks = (velocity + 1.0f) * velocity * 0.5f;
    if (slowing * ticks >= angle)
        return kPhysicsSlower;
    return kPhysicsFaster;
}

S32 EEPhysicsModel::Slot2c(EEComplexUnit *unit, float velocity, float angle)
{
    if (angle < 0.0f)
        angle = -angle;
    if (velocity < 0.0f)
        velocity = -velocity;
    velocity = velocity * gPhysicsThread->GetUnknown88() * unit->FUN_0054a53e();
    KEPT slowing = unit->FUN_0054a504() * (gPhysicsThread->GetUnknown8c() * gPhysicsThread->GetUnknown8c());
    KEPT ticks = (velocity + 1.0f) * velocity * 0.5f;
    if (slowing * ticks >= angle)
        return kPhysicsSlower;
    return kPhysicsFaster;
}

void EEPhysicsModel::FUN_005488af()
{
    for (S32 i = 0; i < kPhysicsModelCount; i++) {
        delete DAT_00919bd0[i];
        DAT_00919bd0[i] = NULL;
    }
}

void EEPhysicsModel::FUN_005488d1(EEComplexUnit *unit)
{
    if (unit->mVelocity == 0.0f && unit->mAngularVelocity.GetYaw() == 0.0f && this != DAT_00919bd0[kPhysicsModelHelicopter]) {
        FUN_0054d136(unit);
        FUN_0054c45c(unit);
    } else {
        FUN_0054de35(unit);
    }
}

void EEPhysicsModel::FUN_00548920(EEComplexUnit *unit, float &velocity, float &yaw)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    float time = gPhysicsThread->mUnknown8c;
    KEPT current = unit->mAngularVelocity.GetYaw();

    unit->GetLocation().Apply(ahead, direction);
    float from = UMArcTan2(-direction.GetX(), direction.GetY());
    if (current < 0.0f) {
        current = (float)(current + unit->FUN_0054a504() * time);
        if (current > 0.0f)
            current = 0.0f;
        current = -unit->FUN_0054a4e7() > current ? -unit->FUN_0054a4e7() : current;
    } else if (current > 0.0f) {
        current = (float)(current - unit->FUN_0054a504() * time);
        if (current < 0.0f)
            current = 0.0f;
        current = unit->FUN_0054a4e7() < current ? unit->FUN_0054a4e7() : current;
    } else {
        current = 0.0f;
    }
    velocity = current;
    yaw = current * time + from;
}

#ifdef PORT
// Where it has a longer way than among those that have arrived already, and would push them for good
bool EEPhysicsModel::IsFarFromItsGoal(EEComplexUnit *unit)
{
    float left = 0.0f;
    return unit->FUN_005ec655(left) == 0 && left > 6.0f;
}
#endif

bool EEPhysicsModel::FUN_00548a3c(EEComplexUnit *unit, EEComplexUnit *other)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    GEVector otherDirection;
    GE3DLine line;
    GE3DLine otherLine;
    GE3DLine across;
    GE3DPoint location;
    float size = unit->mUnknown244;
    bool isGivingUp = false;
    GE3DPoint otherLocation;
    float otherSize = other->mUnknown244;
    float strength = 0.75f;
    float at = 0.0f;
    float otherAt = 0.0f;
    float side = 1.0f;
    float otherSide = 1.0f;
    float otherLeft = 0.0f;
    float left = 0.0f;
    float acrossAt;
    float distance;
    bool isBehind;

    // the lines both go along, as long as they are big
    unit->GetLocation().Apply(ahead, direction);
    other->GetLocation().Apply(ahead, otherDirection);
    direction.Normalize();
    otherDirection.Normalize();
    KEPT angle = UMAbs(UMArcCos(otherDirection.DotProduct(direction)));
    while (angle > kPi)
        angle -= kPi;
    if (angle > kUMHalfPi)
        angle = kPi - angle;
    direction.SetX(direction.GetX() * size);
    direction.SetY(direction.GetY() * size);
    direction.SetZ(direction.GetZ() * size);
    otherDirection.SetX(otherDirection.GetX() * otherSize);
    otherDirection.SetY(otherDirection.GetY() * otherSize);
    otherDirection.SetZ(otherDirection.GetZ() * otherSize);
    unit->GetLocation().GetPosition(location);
    other->GetLocation().GetPosition(otherLocation);
    line.SetStart(location);
    otherLine.SetStart(otherLocation);
    line.SetDirection(direction);
    otherLine.SetDirection(otherDirection);
    bool isCrossing = line.IntersectsIn2D(otherLine, at, otherAt);

    // the other's side: is it right in front, going the same way or the opposite one?
    across = otherLine;
    KEPT x = -otherDirection.GetX();
    otherDirection.SetX(otherDirection.GetY());
    otherDirection.SetY(x);
    across.SetDirection(otherDirection);
    if (line.IntersectsIn2D(across, acrossAt, distance) && UMAbs(distance) * otherSize <= 0.5f
        && ((acrossAt > 0.0f && acrossAt <= (otherSize + size) * 0.5) || unit->GetVelocity() == 0.0f)
        && (float)angle <= kSameWay) {
        isBehind = true;
        if (acrossAt > 0.0f)
            at = 0.5f;
        else
            at = -0.5f;
    } else {
        isBehind = false;
    }
    if (isCrossing) {
        if (at > 0.0f && at < kAlmostHere)
            at = -at;
        if (otherAt > 0.0f && otherAt < kAlmostHere)
            otherAt = -otherAt;
        if (at > 0.0f)
            side = -1.0f;
        else
            side = 1.0f;
        if (otherAt > 0.0f)
            otherSide = -1.0f;
        else
            otherSide = 1.0f;
        if (at < 0.0f)
            at = -at;
        if (otherAt < 0.0f)
            otherAt = -otherAt;
    }
    if (isBehind || (isCrossing && at < 0.75f && otherAt < 0.75f)) {
        if (otherSize <= size && !isBehind && other->FUN_0046123f() > 0.0f) {
            // the larger one pushes, and of two that are as large the one that has further to go waits
            if (unit->GetVelocity() > 0.0f && other->GetVelocity() > 0.0f && otherSize == size) {
                if (other->GetWaypointCount() > 0)
                    other->FUN_005ec655(otherLeft);
                if (unit->GetWaypointCount() > 0)
                    unit->FUN_005ec655(left);
                if (left > otherLeft || (otherLeft == left && other->GetUnitID() < unit->GetUnitID())) {
                    unit->FUN_0054a55b(unit->GetVelocity() * 0.25f);
                    unit->mCollisionResolutionCount = 0.0f;
                }
            }
            float pushX = otherLine.GetDirection().GetX();
            pushX = (1.25f - at) * other->FUN_0046123f() * pushX * otherSide;
            KEPT pushY = otherLine.GetDirection().GetY();
            pushY = (1.25f - at) * other->FUN_0046123f() * pushY * otherSide;
            other->SetUnknown230(other->GetUnknown230() + pushX);
            other->SetUnknown234(other->GetUnknown234() + pushY);
        } else {
            if (unit->GetVelocity() > 0.0f && isBehind) {
#ifdef PORT
                // far from where it goes it stops, and looks for a way again at the next touch
                if (unit->mCollisionState == 2 && IsFixed(kFixLargeUnitsWaitInAJam) && IsFarFromItsGoal(unit)) {
                    unit->FUN_005eff37(NULL);
                    unit->mCollisionResolutionCount = 0.0f;
                    unit->FUN_0054a55b(0.0f);
                    unit->SetCollisionState(0);
                } else
#endif
                if (unit->mCollisionState == 2) {
                    // it has already looked for a way round, and there was none: it gives up
#ifdef PORT
                    EEUGLocation *order;
                    bool isOrdered = unit->GetMoveOrder(order);
                    GE3DPoint to;
                    bool isForced = false;
                    if (isOrdered) {
                        to = order->mLocation;
                        isForced = order->mIsForcedMove;
                    }
#endif
                    unit->FUN_005eff37(NULL);
                    unit->mCollisionResolutionCount = 0.0f;
                    unit->FUN_0054a55b(0.0f);
                    unit->SetPhysicsAction(kPhysicsActionNone);
                    unit->FUN_005e9664(0);
                    unit->SetCollisionState(0);
                    isGivingUp = true;
                    EEUnitGoal *goal = unit->GetCurrentGoal();
                    if (goal != NULL && goal->mKind == kGoalGather
                        && ((EEUGGather *)goal)->mResourceTarget != NULL
                        && ((EEUGGather *)goal)->mResourceTarget->GetResource() == kStone)
                        unit->FUN_005efcf0(kStateFindNewResource);
                    else
                        unit->FUN_005efcf0(kStateIdle);
                    unit->GetClass()->FUN_0061ad41(unit);
#ifdef PORT
                    if (isOrdered)
                        unit->TryAgainLater(to, isForced);
#endif
                } else if (unit->mCollisionState == 0 && other->GetVelocity() == 0.0f) {
                    unit->FUN_005eff37(other);
                } else {
                    strength = (unit->GetVelocity() < at ? at : unit->GetVelocity()) - 0.5f;
                }
            }
            float push = strength + 0.5f;
            float pushX = line.GetDirection().GetX();
            pushX = (push - at) * unit->FUN_0046123f() * pushX * side;
            KEPT pushY = line.GetDirection().GetY();
            pushY = (push - at) * unit->FUN_0046123f() * pushY * side;
            unit->SetUnknown230(unit->GetUnknown230() + pushX);
            unit->SetUnknown234(unit->GetUnknown234() + pushY);
            if (strength > 0.0f) {
                unit->FUN_0054a55b(unit->GetVelocity() * 0.5f);
            } else {
                unit->FUN_0054a55b(0.0f);
                unit->mCollisionResolutionCount += gPhysicsThread->mTickTime;
            }
            if (UMAbs(other->mUnknown230) < kNoPush && UMAbs(other->mUnknown234) < kNoPush) {
                other->SetUnknown230(kNoPush);
                other->SetUnknown234(kNoPush);
            }
        }
    }
    return isGivingUp;
}

bool EEPhysicsModel::FUN_00549179(EEComplexUnit *unit, EEComplexUnit *other)
{
    GE3DPoint location;
    float size = unit->mUnknown244;
    float otherSize = other->mUnknown244;
    KEPT dx = unit->GetX() - other->GetX();
    float dy = unit->GetY() - other->GetY();
    KEPT reach = (otherSize + size) * 0.5f;
    reach *= reach;
    KEPT xSquared = dx * dx;
    KEPT ySquared = dy * dy;

    if (ySquared + xSquared <= reach) {
        if (xSquared == 0.0f && ySquared == 0.0f)
            xSquared = ySquared = 0.1f;
        float distance = (float)ySquared + xSquared;
        float part = xSquared / distance;
        float push = (reach - distance) * (size / otherSize);
        float pushX = dx < 0.0f ? push * part : -(push * part);
        float pushY = dy < 0.0f ? (1.0f - part) * push : -((1.0f - part) * push);
#ifdef PORT
        if (dx == 0.0f && dy == 0.0f && unit->GetUnitID() < other->GetUnitID()) {
            pushX = -pushX;
            pushY = -pushY;
        }
#endif

        if (unit->GetWaypointCount() == 1) {
            // it goes to where the other one is: it's there
            GE3DPoint waypoint;
            float left;
            unit->FUN_005ec49b(waypoint, left);
            GE3DPoint otherLocation = other->GetLocation().GetPosition();
            float radius = otherSize * 0.5f;
            if (waypoint.Get2DPoint().DistanceToSquared(otherLocation.Get2DPoint()) < radius * radius) {
                unit->FUN_0054a55b(0.0f);
                unit->SetCollisionState(8);
            }
        }
        if (otherSize <= size && other->FUN_0046123f() > 0.0f) {
            // both attack: the unit doesn't walk into the other one
            if (otherSize == size && unit->GetClass()->mField_3b0
                && (other->GetPlayer() == unit->GetPlayer() || unit->GetPlayer()->mIsEnemy[other->GetPlayer()->mPlayerNumber] == 0)
                && unit->GetVelocity() > 0.0f && other->mReloadTime != 0 && other->GetCurrentGoal() != NULL
                && other->GetCurrentGoal()->mKind == kGoalAttackUnit && unit->GetCurrentGoal() != NULL
                && unit->GetCurrentGoal()->mKind == kGoalAttackUnit) {
                KEPT left;
                {
                    GE3DPoint target;
                    unit->GetLocation().GetPosition(location);
                    unit->GetCurrentGoal()->FUN_0060aaf0(target);
                    left = location.DistanceToSquared(target);
                }
                if (left < size * 2.0f + 4.0f) {
                    GEVector ahead(0.0f, 1.0f, 0.0f);
                    GEVector offset;
                    GEVector direction;
                    GEVector between;
                    unit->GetLocation().GetPosition(location);
                    location.ComputeVectorTo(other->GetLocation().GetPosition(), between);
                    between.Normalize();
                    unit->GetLocation().Apply(ahead, direction);
                    direction.Normalize();
                    direction.Scale(unit->GetVelocity(), direction);
                    // their dot products, written out: the order of the sums is the original's
                    float towards = direction.GetZ() * between.GetZ() + direction.GetY() * between.GetY()
                                    + direction.GetX() * between.GetX();
                    if (towards > 0.0f) {
                        GETransformation turn(true);
                        turn.SetOrientationYPR(unit->GetLocation().GetYaw(), 0.0f, 0.0f);
                        turn.SetPosition(0.0f, 0.0f, 0.0f);
                        turn.SetElement(3, 0, 0.0f);
                        turn.SetElement(3, 1, 0.0f);
                        turn.SetElement(3, 2, 0.0f);
                        turn.SetElement(3, 3, 1.0f);
                        ahead.SetY(unit->GetVelocity());
                        turn.Apply(ahead, offset);
                        unit->SetUnknown230(unit->GetUnknown230() - offset.GetX());
                        unit->SetUnknown234(unit->GetUnknown234() - offset.GetY());
                        KEPT part = towards / ((between.GetZ() * between.GetZ() + between.GetY() * between.GetY())
                                               + between.GetX() * between.GetX());
                        unit->SetUnknown230(unit->GetUnknown230() - between.GetX() * part);
                        unit->SetUnknown234(unit->GetUnknown234() - between.GetY() * part);
                    }
                }
            }
            KEPT x = pushX;
            float y = pushY;
            EEUnitGoal *goal = unit->GetCurrentGoal();
            if (goal != NULL && goal->mKind == kGoalAttackUnit && other == ((EEUGAttackUnit *)goal)->mTargetUnit) {
                x = pushX * 0.25f;
                y = pushY * 0.25f;
            }
            other->SetUnknown230(other->GetUnknown230() + x);
            other->SetUnknown234(other->GetUnknown234() + y);
        } else if (UMAbs(other->GetUnknown230()) < kNoPush && UMAbs(other->GetUnknown234()) < kNoPush) {
            other->SetUnknown230(kNoPush);
            other->SetUnknown234(kNoPush);
        }
        if (other->GetVelocity() == 0.0f && (otherSize > size || other->FUN_0046123f() == 0.0f)) {
            unit->SetUnknown230(unit->GetUnknown230() - pushX * 2.0f);
            unit->SetUnknown234(unit->GetUnknown234() - pushY * 2.0f);
        }
        if ((EEWorld::DAT_00918300.mField_b7c & kTrampling) != 0 && unit->GetVelocity() > 0.0f && other->GetVelocity() == 0.0f) {
            EEUnitClass *otherClass = other->GetClass();
            if (otherClass->mField_194 == 1 && otherSize < size && distance > DAT_008abc70) {
                EEPlayer *otherPlayer = other->GetPlayer();
                EEPlayer *player = unit->GetPlayer();
                if (player != otherPlayer && player->mIsEnemy[otherPlayer->mPlayerNumber] != 0) {
                    KEPT attack = unit->GetUpgrade()->GetAttack();
                    U32 otherPlayerNumber = otherPlayer->mPlayerNumber;
                    U32 playerNumber = player->mPlayerNumber;
                    S32 family = unit->GetClass()->mAmmoType;
                    float toHit = DAT_008d2050[otherClass->GetWeapon()][unit->GetClass()->GetWeapon()];
                    float hits = DAT_00917de0.FUN_004d5f2c(family, otherClass, playerNumber, otherPlayerNumber) * toHit;
                    if (hits > 0.0f)
                        attack -= URound(other->GetUpgrade()->GetArmor(unit->GetClass()->GetWeapon()));
                    if (hits * attack > 1.0f)
                        other->FUN_006172bc(unit, 1, unit->GetPlayer()->mPlayerNumber, 1);
                }
            }
        }
    }
    return false;
}

void EEPhysicsModel::FUN_005498c4(EEComplexUnit *unit)
{
    float size = unit->mUnknown244;
    bool isPushing = true;

    for (UList<EEComplexUnit *>::Node *node = unit->mUnknownc4.GetFirst(); node != NULL; node = node->mNext) {
        EEComplexUnit *other = node->mData;
#ifdef PORT
        if (IsFixed(kFixPushingIsDecidedForEach))
            isPushing = true;
        if (IsFixed(kFixLargeUnitsPassTheirOwn) && size >= kLargeSize && other->mUnknown244 >= kLargeSize
            && other->FUN_0046123f() > 0.0f && unit->IsPassing(other))
            continue;
#endif
        if (other->mUnknown347) {
            unsigned char otherKind = other->GetCurrentGoalKind();
            if (otherKind == kGoalGather || otherKind == kGoalBuildRepair) {
                if (!unit->mUnknown347) {
                    isPushing = false;
                } else {
                    unsigned char kind = unit->GetCurrentGoalKind();
                    if (kind != otherKind) {
                        isPushing = false;
                    } else {
                        if (kind == kGoalGather)
                            isPushing = ((EEUGGather *)unit->mCurrentGoal)->mResourceTarget == ((EEUGGather *)other->mCurrentGoal)->mResourceTarget;
                        else
                            isPushing = ((EEUGBuildRepair *)unit->mCurrentGoal)->mTargetUnit == ((EEUGBuildRepair *)other->mCurrentGoal)->mTargetUnit;
                    }
                }
            }
        }
        if (other->GetClass()->GetClassType() == kClassGate) {
            EEUCGate *gate = dynamic_cast<EEUCGate *>(other->GetClass());
            if (gate != NULL && node->mData->GetState() != kStateClosed)
                isPushing = false;
            else
                isPushing = true;
        }
        if (isPushing) {
            bool isDone;
            if (size >= kLargeSize && node->mData->mUnknown244 >= kLargeSize && node->mData->FUN_0046123f() > 0.0f)
                isDone = FUN_00548a3c(unit, node->mData);
            else
                isDone = FUN_00549179(unit, node->mData);
            if (isDone)
                break;
        }
    }
}

void EEPhysicsModel::FUN_00549a08(EEComplexUnit *unit)
{
    U2DPoint<S32> tile;
    KEPT speed = kLeastPushSpeed / gPhysicsThread->GetUnknown8c();
    bool isStanding = false;

    speed = unit->FUN_0046123f() > (float)speed ? unit->FUN_0046123f() : (float)speed;
    KEPT scale = DAT_008abc84;
    float x = unit->GetUnknown230() * scale;
    KEPT y = unit->GetUnknown234() * scale;
    float signX;
    float signY;
    if (x > 0.0f)
        signX = 1.0f;
    else
        signX = -1.0f;
    if (y > 0.0f)
        signY = 1.0f;
    else
        signY = -1.0f;
    x = UMAbs(x);
    y = UMAbs(y);
    if (y + x < kLeastPush) {
        y = 0.0f;
        x = 0.0f;
    }
    if (x != 0.0f || y != 0.0f) {
        if (x > speed || y > speed) {
            if (x > y) {
                y = speed / x * y;
                x = speed;
            } else {
                x = speed / y * x;
                y = speed;
            }
        }
        y = (float)y;
        KEPT newX = gPhysicsThread->GetUnknown8c() * signX * x;
        newX = (float)(newX + unit->GetX());
        KEPT newY = gPhysicsThread->GetUnknown8c() * signY * y;
        newY = (float)(newY + unit->GetY());
        tile.SetXY(UMFloor(newX), UMFloor(newY));
        bool isFree = FUN_0062c7c8(tile, unit);
        if (isFree && UMAbs(unit->GetTileX() - tile.GetX()) == 1 && UMAbs(unit->GetTileY() - tile.GetY()) == 1) {
            // not between two that are blocked
            U2DPoint<S32> beside;
            beside.SetXY(tile.GetX(), unit->GetTileY());
            if (!FUN_0062c7c8(beside, unit)) {
                U2DPoint<S32> below;
                below.SetXY(unit->GetTileX(), tile.GetY());
                if (!FUN_0062c7c8(below, unit))
                    isFree = false;
            }
        }
        if (isFree) {
            float blocked = unit->GetCollisionResolutionCount();
            if ((tile.GetX() != unit->GetTileX() || tile.GetY() != unit->GetTileY()) && blocked == 0.0f
                && unit->GetUnknown24c() != 0.0f)
                blocked = gPhysicsThread->GetTickTime() + unit->GetUnknown24c();
            unit->FUN_005f0252(newX, newY, true);
            unit->mCollisionResolutionCount = blocked;
            if (unit->mCurrentPhysicsAction == kPhysicsAction5 && unit->mUnknown244 >= kLargeSize) {
                unit->mAngularVelocity = GEOrientation(0.0f, 0.0f, 0.0f);
                FUN_0056278e("Collision: Turning Unit %d angular velocity set to %f\n", unit->GetUnitID(),
                             GEOrientation(0.0f, 0.0f, 0.0f));
            }
            if (unit->mCurrentPhysicsAction != kPhysicsAction5 && unit->mCurrentPhysicsAction != kPhysicsActionMove) {
                if (y + x > kVisiblePush) {
                    if (unit->GetState() == kStateIdle
                        && (unit->mAnimation == 0 || unit->mAnimation == kAnimationStand
                            || unit->mAnimation == kAnimationStand8)) {
                        unit->FUN_005efd6d(kAnimationWalk, -1, true);
                        unit->SetUnknown337(false);
                        unit->SetUnknown2fc(unit->FUN_006178fb()->mField_84[kAnimationWalk]);
                    } else if (unit->mAnimation == kAnimationWalk) {
                        unit->SetUnknown337(false);
                    }
                } else {
                    isStanding = true;
                }
            }
            unit->mCollisionResolutionCount += gPhysicsThread->GetTickTime();
            unit->FUN_005ee7d7(unit->GetLocation().GetPosition());
            unit->FUN_005f043b(unit->GetLocation(), true);
        } else {
            isStanding = true;
        }
    } else {
        isStanding = true;
    }
    if (isStanding && unit->GetState() == kStateIdle && unit->mAnimation == kAnimationWalk)
        unit->FUN_005efd6d(kAnimationStand, -1, true);
    unit->SetUnknown230(0.0f);
    unit->SetUnknown234(0.0f);
}

void EEPhysicsModel::FUN_00549e61(EEComplexUnit *unit)
{
#ifdef PORT
    if (unit->mRoll != 0.0f) {
        const float less = gPhysicsThread->GetUnknown8c() * 0.5f;
        unit->mRoll = unit->mRoll > less ? unit->mRoll - less : unit->mRoll < -less ? unit->mRoll + less : 0.0f;
    }
#endif
    if ((unit->mUnknown2d8 != 0 && unit->mUnknownc4.GetCount() > 0) || unit->GetCollisionResolutionCount() != 0.0f) {
        if (unit->mUnknown2d8 != 0) {
            bool isActive = false;
            if (unit->GetVelocity() != 0.0f || unit->mAngularVelocity.GetYaw() != 0.0f
                || (unit->GetClass()->GetSpeed() > 0.0f
                    && (UMAbs(unit->GetUnknown230()) >= kNoPush || UMAbs(unit->GetUnknown234()) >= kNoPush))
                || (unit->GetClass()->mField_3b0 && unit->GetCurrentGoal() != NULL
                    && unit->GetCurrentGoal()->mKind == kGoalAttackUnit))
                isActive = true;
            if (isActive) {
                FUN_005498c4(unit);
                FUN_00549a08(unit);
            } else {
                unit->mCollisionResolutionCount = 0.0f;
                if (unit->GetState() == kStateIdle && unit->mAnimation == kAnimationWalk)
                    unit->FUN_005efd6d(kAnimationStand, -1, true);
            }
        } else {
            unit->mCollisionResolutionCount = 0.0f;
        }
    }
}

void EEPhysicsModel::FUN_00549f82(EEComplexUnit *unit)
{
    switch (unit->mCurrentPhysicsAction) {
    case kPhysicsActionMove:
        FUN_0054d7ae(unit);
        FUN_00549e61(unit);
        break;
    case kPhysicsAction1:
        FUN_0054da82(unit);
        FUN_00549e61(unit);
        break;
    case kPhysicsAction2:
        FUN_0054ddff(unit);
        break;
    case kPhysicsAction3:
        FUN_005488d1(unit);
        FUN_00549e61(unit);
        break;
    case kPhysicsAction4:
        FUN_0054de35(unit);
        FUN_00549e61(unit);
        break;
    case kPhysicsAction5:
        FUN_0054e0f1(unit);
        FUN_00549e61(unit);
        break;
    default:
        if (unit->mHitPoints > 0)
            FUN_00549e61(unit);
        break;
    }
}

bool EEPhysicsModel::FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw)
{
    GE3DLine line;
    GE3DLine way;
    GE3DPlane unused;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    S32 x = UMFloor(location.GetX());
    S32 y = UMFloor(location.GetY());
    float at;
    bool isInside = true;

    if (offset.GetX() != 0.0f || offset.GetY() != 0.0f || offset.GetZ() != 0.0f) {
        way.SetStart(location);
        way.SetDirection(offset);
        if (map->FUN_004039ac(x, y) != NULL) {
            if (map->FUN_004039ac(x - 1, y - 1) == NULL) {
                if (map->mTerrainMesh.GetLeftPlane().IsPointOnOrBelowPlane(location)) {
                    isInside = false;
                    if (!way.Intersects(map->mTerrainMesh.GetLeftPlane(), at) || at > 0.0f || at < -1.0f)
                        at = -1.0f;
                    way.GetPointAt(at, location);
                    location.SetX(location.GetX() + kEdge);
                    location.SetY(location.GetY() + kEdge);
                    if (map->mTerrainMesh.GetLeftPlane().IsPointOnOrBelowPlane(location)) {
                        line.Define(location, map->mTerrainMesh.GetLeftPlane().GetNormal());
                        line.Intersects(map->mTerrainMesh.GetLeftPlane(), at);
                        line.GetPointAt(at, location);
                        location.SetX(location.GetX() + kEdge);
                        location.SetY(location.GetY() + kEdge);
                    }
                    way.SetStart(location);
                }
            } else if (map->FUN_004039ac(x + 1, y + 1) == NULL) {
                if (map->mTerrainMesh.GetRightPlane().IsPointOnOrBelowPlane(location)) {
                    isInside = false;
                    if (!way.Intersects(map->mTerrainMesh.GetRightPlane(), at) || at > 0.0f || at < -1.0f)
                        at = -1.0f;
                    way.GetPointAt(at, location);
                    location.SetX(location.GetX() - kEdge);
                    location.SetY(location.GetY() - kEdge);
                    if (map->mTerrainMesh.GetRightPlane().IsPointOnOrBelowPlane(location)) {
                        line.Define(location, map->mTerrainMesh.GetRightPlane().GetNormal());
                        line.Intersects(map->mTerrainMesh.GetRightPlane(), at);
                        line.GetPointAt(at, location);
                        location.SetX(location.GetX() - kEdge);
                        location.SetY(location.GetY() - kEdge);
                    }
                    way.SetStart(location);
                }
            }
            if (map->FUN_004039ac(x - 1, y + 1) == NULL) {
                if (map->mTerrainMesh.GetFrontPlane().IsPointOnOrBelowPlane(location)) {
                    isInside = false;
                    if (!way.Intersects(map->mTerrainMesh.GetFrontPlane(), at) || at > 0.0f || at < -1.0f)
                        at = -1.0f;
                    way.GetPointAt(at, location);
                    location.SetX(location.GetX() + kEdge);
                    location.SetY(location.GetY() - kEdge);
                    if (map->mTerrainMesh.GetFrontPlane().IsPointOnOrBelowPlane(location)) {
                        line.Define(location, map->mTerrainMesh.GetFrontPlane().GetNormal());
                        line.Intersects(map->mTerrainMesh.GetFrontPlane(), at);
                        line.GetPointAt(at, location);
                        location.SetX(location.GetX() + kEdge);
                        location.SetY(location.GetY() - kEdge);
                    }
                }
            } else if (map->GetTile(x + 1, y - 1) == NULL) {
                if (map->mTerrainMesh.GetBackPlane().IsPointOnOrBelowPlane(location)) {
                    isInside = false;
                    if (!way.Intersects(map->mTerrainMesh.GetBackPlane(), at) || at > 0.0f || at < -1.0f)
                        at = -1.0f;
                    way.GetPointAt(at, location);
                    location.SetX(location.GetX() - kEdge);
                    location.SetY(location.GetY() + kEdge);
                    if (map->mTerrainMesh.GetBackPlane().IsPointOnOrBelowPlane(location)) {
                        line.Define(location, map->mTerrainMesh.GetBackPlane().GetNormal());
                        line.Intersects(map->mTerrainMesh.GetBackPlane(), at);
                        line.GetPointAt(at, location);
                        location.SetX(location.GetX() - kEdge);
                        location.SetY(location.GetY() + kEdge);
                    }
                }
            }
        } else {
            way.GetPointAt(-1.0f, location);
            isInside = false;
        }
    }
    return isInside;
}

void FUN_0056278e(const char *, U32, GEOrientation)
{
}
