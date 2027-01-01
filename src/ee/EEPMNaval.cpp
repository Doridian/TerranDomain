#include "EEPMNaval.h"

#include "../common/Fixes.h"
#include "../lle/GE3DLine.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEOrientation.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEUGAttackUnit.h"
#include "EEUGGather.h"
#include "EEUGHealUnit.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#define kPi 3.1415927f

static const float kSwingSpeed = 0.0015707965f;     // of a ship on the waves, in a millisecond
static const float kSameWay = 0.08726647f;          // 5 degrees
static const float kAlmostHere = 0.25f;             // of another's size
static const float kNoPush = 0.001f;
static const float kBlockedTime = 0.33f;            // the part of the time in somebody's way that counts
static const float kOne = 1.0f;                     // a factor somebody tried
static const float kLeastPushSpeed = 0.005f;        // in a tick
static const float kLeastPush = 0.02f;
static const float kLargeSize = 1.0f;
static const float kVisiblePush = 0.03f;            // from which on a unit walks when it is pushed

const S32 kStone = 3;                               // EEUnit::GetResource

// animations
const U32 kAnimationStand = 7;
const U32 kAnimationStand8 = 8;
const U32 kAnimationWalk = 13;

void EEPMNaval::FUN_0054d7ae(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), 0.0f);
    EEUnitClass *unitClass = unit->GetClass();
    GE3DPoint waypoint;
    GEVector ahead;
    GEVector offset;
    GEOrientation angularVelocity;
    float time = gPhysicsThread->GetUnknown8c();
    KEPT distance;
    float left;
    float yawVelocity;
    float yaw;

    if (unit->FUN_005ec69d(waypoint) == 0) {
        waypoint.SetZ(0.0f);
        distance = UMFastMath::Sqrt((waypoint.GetX() - position.GetX()) * (waypoint.GetX() - position.GetX())
                                    + (waypoint.GetY() - position.GetY()) * (waypoint.GetY() - position.GetY()));
        if (distance < 0.05f)
            distance = 0.0f;
        FUN_005484d9(unit, position, waypoint, left, yawVelocity, yaw, false);
        angularVelocity.SetYaw(yawVelocity);
        unit->SetAngularVelocity(angularVelocity);
        location.SetOrientationYPR(yaw, 0.0f, 0.0f);
        float velocity = FUN_0054858e(unit, distance, left);
        unit->FUN_0054a55b(velocity);
        ahead.SetY(velocity * time);
        location.Apply(ahead, offset);
        position += offset;
        bool isInside = FUN_00549ff3(unit, offset, position, yaw);
        location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
        if (!isInside)
            location.SetOrientationYPR(yaw, 0.0f, 0.0f);
        unit->SetUnknown33f(unitClass->FUN_006213d8(unit, distance));
        unit->FUN_005f043b(location, true);
        FUN_0054c45c(unit);
    }
}

// Swings on the waves
void EEPMNaval::FUN_0054c45c(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;

    location.Apply(ahead, direction);
    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    KEPT swing = gPhysicsThread->GetTickTime() * kSwingSpeed + unit->GetUnknown220();
    while (swing > kPi)
        swing -= kUMTwoPi;
    unit->SetUnknown220(swing);
    float height = (UMSin(swing) + 1.0f) * 0.5f;
    KEPT pitch = (height - 0.5f) * unit->GetClass()->GetField_2c8();
    location.SetOrientationYPR(yaw, pitch, 0.0f);
    location.SetPosition(location.GetX(), location.GetY(), -(unit->GetClass()->GetField_358() * height));
    unit->FUN_005f043b(location, true);
}

void EEPMNaval::FUN_0054da82(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), 0.0f);
    GE3DPoint target;
    GEVector ahead;
    GEVector offset;
    GEOrientation angularVelocity;
    EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
    EEUGHealUnit *heal = dynamic_cast<EEUGHealUnit *>(unit->GetCurrentGoal());
    float acceleration = unit->FUN_0054a4ca();
    float velocity = unit->GetVelocity();
    float time = gPhysicsThread->GetUnknown8c();
    float left;
    float yawVelocity;
    float yaw;

    if (attack != NULL && attack->mTargetUnit->GetComplexUnit() != NULL) {
        target.SetX(attack->mTargetUnit->GetComplexUnit()->GetX());
        target.SetY(attack->mTargetUnit->GetComplexUnit()->GetY());
    } else if (heal != NULL) {
        target.SetX(heal->FUN_004a9a9e()->GetX());
        target.SetY(heal->FUN_004a9a9e()->GetY());
    } else {
        unit->GetCurrentGoal()->FUN_0060aaf0(target);
    }
    target.SetZ(0.0f);
    if (unit->FUN_006178fb()->FUN_0040dd91() == 0)
        FUN_005484d9(unit, position, target, left, yawVelocity, yaw, true);
    else
        FUN_00548920(unit, yawVelocity, yaw);       // the turret turns, not the unit
    angularVelocity.SetYaw(yawVelocity);
    unit->SetAngularVelocity(angularVelocity);
    location.SetOrientationYPR(yaw, 0.0f, 0.0f);
    float newVelocity = velocity - time * acceleration;
    if (newVelocity < 0.0f)
        newVelocity = 0.0f;
    unit->FUN_0054a55b(newVelocity);
    ahead.SetY(newVelocity * time);
    location.Apply(ahead, offset);
    position += offset;
    bool isInside = FUN_00549ff3(unit, offset, position, yaw);
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    if (!isInside)
        location.SetOrientationYPR(yaw, 0.0f, 0.0f);
    unit->FUN_005f043b(location, true);
    FUN_0054c45c(unit);
}

void EEPMNaval::FUN_00549a08(EEComplexUnit *unit)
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
            unit->mCollisionResolutionCount += gPhysicsThread->mTickTime;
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

// A wreck goes down, one end first
void EEPMNaval::FUN_0054ddff(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GEOrientation angularVelocity(unit->mAngularVelocity);
    EEUnitClass *unitClass = unit->GetClass();
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    float time = gPhysicsThread->GetUnknown8c();
    float roll = 0.0f;
    float velocity;
    float newPitch;

    location.Apply(ahead, direction);
    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    KEPT pitch = UMArcCos(-direction.GetZ()) - kUMHalfPi;
    if (yaw >= -0.7853982f && yaw <= 2.3561945f && angularVelocity.GetPitch() >= 0.0f) {
        if (pitch < 1.2566371f) {
            FUN_005480a2(unit, pitch, 1.2566371f, velocity, newPitch);
            angularVelocity.SetPitch(velocity);
            pitch = newPitch;
        }
    } else if (pitch > -1.2566371f) {
        FUN_005480a2(unit, pitch, -1.2566371f, velocity, newPitch);
        angularVelocity.SetPitch(velocity);
        pitch = newPitch;
    }
    if (unitClass->GetField_e8() <= 3.0f) {
        if (yaw >= -2.3561945f && yaw <= 0.7853982f)
            roll = UMAbs(pitch) * -0.5f;
        else
            roll = UMAbs(pitch) * 0.5f;
    }
    location.SetOrientationYPR(yaw, pitch, roll);
    unit->mAngularVelocity = angularVelocity;
    KEPT part = UMAbs((float)pitch) * (float)(1.0f / kPi);
    position.SetZ(position.GetZ() - part * unitClass->GetSpeed() * time);
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    unit->FUN_005f043b(location, true);
}

void EEPMNaval::FUN_005480a2(EEComplexUnit *unit, float pitch, float newPitch, float &velocity, float &result)
{
    float time = gPhysicsThread->GetUnknown8c();
    float acceleration = unit->GetClass()->GetAngularAcceleration();
    float most = unit->GetClass()->GetSpeed();      // not its angular velocity
#ifdef PORT
    if (IsFixed(kFixSinkingShipsTipAsTheyTurn))
        most = unit->GetClass()->GetMaxAngularVelocity();
#endif
    KEPT current = unit->mAngularVelocity.GetPitch();

    newPitch -= pitch;
    switch (FUN_0054f7c7(unit, current, newPitch)) {
    case kPhysicsKeep:
        break;
    case kPhysicsFaster:
        if (newPitch < 0.0f) {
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
        if (newPitch < 0.0f) {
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

S32 EEPMNaval::FUN_0054f7c7(EEComplexUnit *unit, float velocity, float angle)
{
    if (angle < 0.0f)
        angle = -angle;
    if (velocity < 0.0f)
        velocity = -velocity;
    KEPT ticks = gPhysicsThread->GetUnknown88() * velocity / unit->GetClass()->GetAngularAcceleration();
    float time = gPhysicsThread->GetUnknown8c();
    KEPT stop = (ticks * (ticks + 1.0f) * 0.5f) * (time * time) * unit->GetClass()->GetAngularAcceleration();
    if (angle <= stop)
        return kPhysicsSlower;
    return kPhysicsFaster;
}

bool EEPMNaval::FUN_00548a3c(EEComplexUnit *unit, EEComplexUnit *other)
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
    if (line.IntersectsIn2D(across, acrossAt, distance) && UMAbs(distance) * otherSize <= 0.75f
        && (acrossAt > 0.0f || unit->GetVelocity() == 0.0f)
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
        EEUnitGoal *goal = other->GetCurrentGoal();
        if (otherSize <= size && other->mUnknown320 < gPhysicsThread->GetTime()
            && (goal == NULL || goal->mKind != kGoalAttackUnit) && !isBehind) {
            // the larger one pushes
            float pushX = otherLine.GetDirection().GetX();
            pushX = other->FUN_0046123f() * pushX * otherSide;
            float pushY = otherLine.GetDirection().GetY();
            pushY = other->FUN_0046123f() * pushY * otherSide;
            if (otherSide < 0.0f && otherAt > at) {
                other->FUN_0054a55b(0.0f);
                other->SetAngularVelocity(GEOrientation(0.0f, 0.0f, 0.0f));
            }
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
            if (unit->GetVelocity() == 0.0f && unit->GetYawVelocity() == 0.0f && other->GetVelocity() == 0.0f
                && other->GetYawVelocity() == 0.0f) {
                // neither moves: this one is left alone for five seconds
                unit->SetUnknown230(kNoPush);
                unit->SetUnknown234(kNoPush);
                unit->mUnknown320 = gPhysicsThread->GetTime() + 5000;
            } else {
                float push = strength + 0.5f;
                float pushX = line.GetDirection().GetX();
                pushX = (push - at) * unit->FUN_0046123f() * pushX * side;
                KEPT pushY = line.GetDirection().GetY();
                pushY = (push - at) * unit->FUN_0046123f() * pushY * side;
                unit->SetUnknown230(unit->GetUnknown230() + pushX);
                unit->SetUnknown234(unit->GetUnknown234() + pushY);
                if (side < 0.0f) {
                    unit->FUN_0054a55b(0.0f);
                    unit->mAngularVelocity = GEOrientation(0.0f, 0.0f, 0.0f);
                }
            }
            if (strength > 0.0f) {
                unit->FUN_0054a55b(unit->GetVelocity() * 0.5f);
            } else {
                unit->FUN_0054a55b(0.0f);
                unit->mCollisionResolutionCount += gPhysicsThread->GetTickTime();
            }
        }
    }
    return isGivingUp;
}

void EEPMNaval::FUN_0054d136(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;

    location.SetZ(0.0f);
    location.Apply(ahead, direction);
    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    location.SetOrientationYPR(yaw, 0.0f, 0.0f);
    unit->FUN_005f043b(location, true);
}

void EEPMNaval::FUN_0054de35(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GETransformation newLocation(true);
    GE3DPoint position(location.GetX(), location.GetY(), 0.0f);
    GEOrientation angularVelocity;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector offset;
    float time = gPhysicsThread->GetUnknown8c();
    float yawVelocity;
    float yaw;

    FUN_00548920(unit, yawVelocity, yaw);
    angularVelocity.SetYaw(yawVelocity);
    unit->SetAngularVelocity(angularVelocity);
    newLocation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    newLocation.SetPosition(0.0f, 0.0f, 0.0f);
    newLocation.SetElement(3, 0, 0.0f);
    newLocation.SetElement(3, 1, 0.0f);
    newLocation.SetElement(3, 2, 0.0f);
    newLocation.SetElement(3, 3, 1.0f);
    float velocity = unit->GetVelocity() - unit->FUN_0054a4ca() * time;
    if (velocity < 0.0f)
        velocity = 0.0f;
    if (unit->FUN_0046123f() < velocity)
        velocity = unit->FUN_0046123f();
    unit->FUN_0054a55b(velocity);
    if (yawVelocity != 0.0f || velocity != 0.0f) {
        ahead.SetY(velocity * time);
        newLocation.Apply(ahead, offset);
        position += offset;
        bool isInside = FUN_00549ff3(unit, offset, position, yaw);
        newLocation.SetPosition(position.GetX(), position.GetY(), position.GetZ());
        if (!isInside)
            newLocation.SetOrientationYPR(yaw, 0.0f, 0.0f);
        unit->FUN_005f043b(newLocation, true);
    } else {
        FUN_0054d136(unit);
    }
    FUN_0054c45c(unit);
}

void EEPMNaval::FUN_0054e0f1(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    GEOrientation angularVelocity;
    EEUGLocation *goal = dynamic_cast<EEUGLocation *>(unit->GetCurrentGoal());
    float left;
    float yawVelocity;
    float yaw;

    if (goal != NULL) {
        if (unit->GetVelocity() != 0.0f) {
            FUN_0054de35(unit);
        } else {
            location.Apply(ahead, direction);
            float current = UMArcTan2(-direction.GetX(), direction.GetY());
            FUN_00548266(unit, current, goal->GetYaw(), left, yawVelocity, yaw, false);
            angularVelocity.SetYaw(yawVelocity);
            unit->SetAngularVelocity(angularVelocity);
            location.SetOrientationYPR(yaw, 0.0f, 0.0f);
            location.SetZ(0.0f);
            unit->FUN_005f043b(location, true);
            FUN_0054c45c(unit);
        }
    }
}

// Where the unit may go of the way it wants to: all of it, or along one axis
// past what is in its way
bool EEPMNaval::FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw)
{
    EEUnit *blocker = NULL;
    GE3DPoint waypoint;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float unused = 0.0f;
    S32 x = UMFloor(location.GetX());
    S32 y = UMFloor(location.GetY());
    bool hasTriedY = false;
    bool hasTriedX = false;
    bool isGoingOn = true;
    bool isFree;

    RTSTile *tile = map->FUN_004039ac(x, y);
    isFree = tile != NULL;
    if (tile != NULL) {
        while (tile != NULL && isFree) {
            if (tile == unit->mTile) {
                tile = NULL;
            } else {
                if (unit->GetClass()->mCanEnter[tile->mTerrainType] && !map->IsOnEdge(x, y)) {
                    // submarines and what isn't one, by the depth
                    S32 depth = tile->mUnknown14;
                    isFree = true;
                    if (depth != 0) {
                        if (depth < 0)
                            isFree = unit->mUnknown2e0 == 0;
                        else
                            isFree = unit->mUnknown2e0 != 3;
                    }
    #ifdef PORT
                bool isOpen = isFree;       // for units of its kind
#endif
                for (RTSTileUnit *node = tile->mFirstUnit; isFree && node != NULL; node = node->mNext) {
                        blocker = (EEUnit *)node->mUnit;
                        isFree = blocker->FUN_006167c7(unit);
                    }
    #ifdef PORT
                if (IsFixed(kFixTerrainIsNotTakenForAUnit) && (isFree || !isOpen))
                    blocker = NULL;
#endif
                if (isFree && unit->GetTileX() - x != 0 && unit->GetTileY() - y != 0) {
                        // not between two that are blocked
                        U2DPoint<S32> beside;
                        beside.SetXY(x, unit->GetTileY());
                        if (!FUN_0062c7c8(beside, unit)) {
                            U2DPoint<S32> below;
                            below.SetXY(unit->GetTileX(), y);
                            if (!FUN_0062c7c8(below, unit))
                                isFree = false;
                        }
                    }
                } else {
                    isFree = false;
                }
                if (isFree) {
                    tile = NULL;
                } else {
                    if (blocker != NULL && unit->FUN_005ec69d(waypoint) == 0 && UMFloor(waypoint.GetX()) == x
                        && UMFloor(waypoint.GetY()) == y) {
                        // somebody stands where it wants to go
                        unit->FUN_005eff37(blocker);
                        unit->SetCollisionState(2);
                        location -= offset;
                        tile = NULL;
                        isGoingOn = false;
                    }
                    if (isGoingOn) {
                        if (!hasTriedY) {
                            location.SetX(location.GetX() - offset.GetX());
                            x = UMFloor(location.GetX());
                            tile = map->GetTile(x, y);
                            isFree = tile != NULL;
                            hasTriedY = true;
                        } else if (!hasTriedX) {
                            location.SetX(location.GetX() + offset.GetX());
                            location.SetY(location.GetY() - offset.GetY());
                            x = UMFloor(location.GetX());
                            y = UMFloor(location.GetY());
                            tile = map->GetTile(x, y);
                            isFree = tile != NULL;
                            hasTriedX = true;
                        } else {
                            location.SetX(location.GetX() - offset.GetX());
                            tile = NULL;
                        }
                    }
                }
            }
        }
    } else {
        isFree = false;
        location.SetX(location.GetX() - offset.GetX());
        location.SetY(location.GetY() - offset.GetY());
    }
    if (isFree)
        isFree = EEPhysicsModel::FUN_00549ff3(unit, offset, location, unused);
    if (isGoingOn)
        unit->mCollisionResolutionCount =
            unit->GetCollisionResolutionCount() + gPhysicsThread->GetTickTime() * kBlockedTime;
    return isFree;
}

void EEPMNaval::FUN_005498c4(EEComplexUnit *unit)
{
    EEPhysicsModel::FUN_005498c4(unit);
}

void EEPMNaval::FUN_00549e61(EEComplexUnit *unit)
{
    EEPhysicsModel::FUN_00549e61(unit);
}
