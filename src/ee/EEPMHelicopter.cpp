#include "EEPMHelicopter.h"

#include "../lle/GE3DPoint.h"
#include "../lle/GEOrientation.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/U2DPoint.h"
#include "../lle/UMath.h"
#include "EEAction.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEMap.h"
#include "EEUGAttackUnit.h"
#include "EEUGCastCalamity.h"
#include "EEUGHealUnit.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

#define kPi 3.1415927f

static const float kLeastPush = 0.02f;
static const float kLeastPushSpeed = 0.005f;        // in a tick
static const float kLargeSize = 1.0f;
static const float kBobbing = 0.0015707965f;        // a quarter turn in a second

const U32 kAnimation5 = 5;

void EEPMHelicopter::FUN_0054d7ae(EEComplexUnit *unit)
{
    FUN_0054d136(unit);
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GE3DPoint waypoint;
    GEVector ahead;
    GEVector offset;
    float time = gPhysicsThread->GetUnknown8c();
    float altitude = unit->GetCruiseAltitude();
    KEPT distance;
    float newPitch;
    GEOrientation angularVelocity;
    float left;
    float yawVelocity;
    float yaw;
    float pitchVelocity;
    float pitch;

    location.SetOrientationYPR(unit->mUnknown188.GetYaw(), unit->mUnknown188.GetPitch(), unit->mUnknown188.GetRoll());
    if (unit->GetWaypointCount() > 0) {
        unit->FUN_005ec69d(waypoint);
        waypoint.SetZ(altitude);
        distance = position.DistanceTo(waypoint);
        if (distance >= 0.05f) {
            newPitch = UMArcCos(-((waypoint.GetZ() - position.GetZ()) / (float)distance)) - kUMHalfPi;
        } else {
            distance = 0.0f;
            position = waypoint;
            newPitch = 0.0f;
        }
    } else {
        distance = 0.0f;
        waypoint = position;
        newPitch = 0.0f;
    }
    FUN_005484d9(unit, position, waypoint, left, yawVelocity, yaw, false);
    FUN_005480a2(unit, unit->mUnknown188.GetPitch(), newPitch, pitchVelocity, pitch);
    angularVelocity.SetYaw(yawVelocity);
    angularVelocity.SetPitch(pitchVelocity);
    unit->SetAngularVelocity(angularVelocity);
    unit->SetUnknown188(GEOrientation(yaw, pitch, 0.0f));
    location.SetOrientationYPR(yaw, pitch, 0.0f);
    float velocity = FUN_0054858e(unit, distance, left);
    unit->FUN_0054a55b(velocity);
    ahead.SetY(velocity * time);
    location.Apply(ahead, offset);
    position += offset;
    FUN_00549ff3(unit, offset, position, yaw);
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    float shownPitch = FUN_0054b4ea(unit, pitch);
    location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity));
    unit->SetUnknown33f(unit->GetClass()->FUN_006213d8(unit, distance));
    unit->FUN_005f043b(location, true);
    FUN_0054c45c(unit);
}

void EEPMHelicopter::FUN_0054c45c(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    KEPT angle = gPhysicsThread->GetTickTime() * kBobbing + unit->GetUnknown220();

    while (angle > kPi)
        angle -= kUMTwoPi;
    unit->SetUnknown220(angle);
    KEPT up = (UMSin(angle) + 1.0f) * 0.5f;
    position.SetZ(position.GetZ() - unit->GetClass()->GetField_358() * up);
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    unit->FUN_005f043b(location, true);
}

// It slows down and turns to what it attacks, casts at or heals
void EEPMHelicopter::FUN_0054da82(EEComplexUnit *unit)
{
    FUN_0054d136(unit);
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GE3DPoint target;
    GEVector ahead;
    GEVector offset;
    EEUnitGoal *goal = unit->GetCurrentGoal();
    EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(goal);
    EEUGCastCalamity *cast = dynamic_cast<EEUGCastCalamity *>(goal);
    EEUGHealUnit *heal = dynamic_cast<EEUGHealUnit *>(goal);
    float velocity = unit->GetVelocity();
    float acceleration = unit->FUN_0054a4ca();
    float time = gPhysicsThread->GetUnknown8c();
    float altitude = unit->GetCruiseAltitude();
    GEOrientation angularVelocity;
    float left;
    float yawVelocity;
    float yaw;
    float pitchVelocity;
    float pitch;

    location.SetOrientationYPR(unit->mUnknown188.GetYaw(), unit->mUnknown188.GetPitch(), unit->mUnknown188.GetRoll());
    if (attack != NULL) {
        if (attack->mTargetUnit->GetComplexUnit() != NULL) {
            target.SetX(attack->mTargetUnit->GetComplexUnit()->GetX());
            target.SetY(attack->mTargetUnit->GetComplexUnit()->GetY());
        } else {
            target.SetX(attack->mTargetUnit->GetTileX() + 0.5f);
            target.SetY(attack->mTargetUnit->GetTileY() + 0.5f);
        }
    } else if (cast != NULL) {
        cast->FUN_0060e605(target);
    } else if (heal != NULL) {
        target.SetX(heal->FUN_004a9a9e()->GetX());
        target.SetY(heal->FUN_004a9a9e()->GetY());
    } else {
        goal->FUN_0060aaf0(target);
    }
    target.SetZ(altitude);
    float distance = position.DistanceTo(target);
    FUN_005484d9(unit, position, target, left, yawVelocity, yaw, false);
    FUN_005480a2(unit, unit->mUnknown188.GetPitch(), 0.0f, pitchVelocity, pitch);
    angularVelocity.SetYaw(yawVelocity);
    angularVelocity.SetPitch(pitchVelocity);
    unit->SetAngularVelocity(angularVelocity);
    unit->SetUnknown188(GEOrientation(yaw, pitch, 0.0f));
    location.SetOrientationYPR(yaw, pitch, 0.0f);
    float newVelocity = velocity - acceleration * time;
    if (newVelocity < 0.0f)
        newVelocity = 0.0f;
    unit->FUN_0054a55b(newVelocity);
    ahead.SetY(newVelocity * time);
    location.Apply(ahead, offset);
    position += offset;
    FUN_00549ff3(unit, offset, position, yaw);
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    float shownPitch = FUN_0054b4ea(unit, pitch);
    location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity));
    unit->SetUnknown33f(unit->GetClass()->FUN_006213d8(unit, distance));
    unit->FUN_005f043b(location, true);
    FUN_0054c45c(unit);
}

// Moves it by what pushes it
void EEPMHelicopter::FUN_00549a08(EEComplexUnit *unit)
{
    KEPT speed = kLeastPushSpeed / gPhysicsThread->GetUnknown8c();

    speed = unit->GetVelocity() > (float)speed ? unit->GetVelocity() : (float)speed;
    float scale = DAT_008abc84;
    KEPT x = unit->GetUnknown230() * scale;
    float y = unit->GetUnknown234() * scale;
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
        float newX = gPhysicsThread->GetUnknown8c() * signX * x;
        newX += unit->GetX();
        float newY = gPhysicsThread->GetUnknown8c() * signY * y;
        newY += unit->GetY();
        S32 tileY = UMFloor(newY);
        S32 tileX = UMFloor(newX);
        U2DPoint<S32> tile;
        tile.SetXY(tileX, tileY);
        if (FUN_0062c7c8(tile, unit)) {
            unit->FUN_005f0252(newX, newY, true);
            if (unit->mCurrentPhysicsAction == kPhysicsAction5
                && unit->GetClass()->GetInnerCollisionSphere() >= kLargeSize) {
                unit->mAngularVelocity = GEOrientation(0.0f, 0.0f, 0.0f);
                FUN_0056278e("Collision: Turning Unit %d angular velocity set to %f\n", unit->GetUnitID(),
                             GEOrientation(0.0f, 0.0f, 0.0f));
            }
            unit->mCollisionResolutionCount += gPhysicsThread->mTickTime;
        }
    }
    unit->SetUnknown230(0.0f);
    unit->SetUnknown234(0.0f);
}

// how it leans forward: the more, the faster it is
KEPT EEPMHelicopter::FUN_0054b4ea(EEComplexUnit *unit, float pitch)
{
    KEPT part = unit->GetVelocity() / unit->FUN_0046123f();

    if (unit->GetClass()->GetField_1c8())
        part *= pitch;
    else
        part = 0.0f;
    return part;
}

KEPT EEPMHelicopter::FUN_0055108f(EEComplexUnit *unit, float velocity)
{
    KEPT part;

    if (unit->GetClass()->GetField_1c9()) {
        if (velocity < 0.0f) {
            part = velocity / unit->FUN_0054a4e7() + (1.0f - 0.9f);
            if (part > 0.0f)
                part = 0.0f;
        } else {
            part = velocity / unit->FUN_0054a4e7() - (1.0f - 0.9f);
            if (part < 0.0f)
                part = 0.0f;
        }
#ifdef PORT
        part *= (float)(1.0f / 0.9f);
#else
        part /= 0.9f;                       // VC6 makes it the same
#endif
        part *= unit->GetClass()->GetField_1cc();
    } else {
        part = 0.0f;
    }
    return part;
}

S32 EEPMHelicopter::FUN_00548645(EEComplexUnit *unit, float distance, float angle)
{
    float acceleration = unit->FUN_0054a4ca();
    float time = gPhysicsThread->GetUnknown8c();
    float velocity = unit->GetVelocity();
    KEPT steps = unit->FUN_0054a521() * gPhysicsThread->GetUnknown88() * velocity;
    S32 result;
    float left;

    float stop = (time * time) * ((steps + 1.0f) * steps * 0.5f) * acceleration;
    if (stop < 0.0001f)
        stop = 0.0f;
    KEPT turn = unit->mAngularVelocity.GetYaw() * (distance * 0.5f) * time;
    if (turn < 0.0f)
        turn = -turn;
    if (angle < -0.7853982f || angle > 0.7853982f) {
        if (velocity * time < turn) {
            if ((time * acceleration + velocity) * time < turn)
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
    if (left <= stop)
        result = kPhysicsSlower;
    return result;
}

// It falls, turning, and explodes on the ground
void EEPMHelicopter::FUN_0054ddff(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint newPosition;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector offset;
    float time = gPhysicsThread->GetUnknown8c();
    float most = unit->mUpgrade->GetMaxAngularVelocity();
    KEPT angularAcceleration = unit->mUpgrade->GetAngularAcceleration();
    float acceleration = unit->FUN_0054a4ca();
    float velocity = unit->GetVelocity();
    float yawVelocity = unit->mAngularVelocity.GetYaw();
    float pitch = unit->mAngularVelocity.GetPitch();
    bool isFlying = position.GetZ() > 0.0f;
    S32 tileY = UMFloor(position.GetY());
    S32 tileX = UMFloor(position.GetX());
    RTSTile *oldTile = map->FUN_004039ac(tileX, tileY);
    RTSTile *tile;

    if (isFlying) {
        // one that falls turns faster
        angularAcceleration *= 7.5f;
        most *= 7.5f;
        if (unit->GetClass()->GetField_1c9() && unit->GetClass()->GetField_1c8()) {
            if (yawVelocity < 0.0f) {
                yawVelocity -= angularAcceleration * time;
                if (yawVelocity < -most)
                    yawVelocity = -most;
            } else {
                yawVelocity += angularAcceleration * time;
                if (yawVelocity > most)
                    yawVelocity = most;
            }
        } else {
            yawVelocity -= angularAcceleration * time;
            if (yawVelocity < 0.0f)
                yawVelocity = 0.0f;
        }
        pitch -= angularAcceleration * time;
        if (pitch < -1.5707964f)
            pitch = -1.5707964f;
        unit->SetAngularVelocity(GEOrientation(yawVelocity, pitch, 0.0f));
        location.Revolve(yawVelocity * time, 0.0f, 0.0f);
        location.Apply(ahead, offset);
        float yaw = UMArcTan2(-offset.GetX(), offset.GetY());
        GETransformation direction(true);
        direction.SetOrientationYPR(yaw, pitch, 0.0f);
        direction.SetPosition(0.0f, 0.0f, 0.0f);
        direction.SetElement(3, 0, 0.0f);
        direction.SetElement(3, 1, 0.0f);
        direction.SetElement(3, 2, 0.0f);
        direction.SetElement(3, 3, 1.0f);
        velocity += acceleration * time;
        if (unit->FUN_0046123f() < velocity)
            velocity = unit->FUN_0046123f();
        unit->FUN_0054a55b(velocity);
        ahead.SetX(0.0f);
        ahead.SetY(velocity * time);
        ahead.SetZ(0.0f);
        direction.Apply(ahead, offset);
        newPosition = position;
        newPosition += offset;
        S32 newY = UMFloor(newPosition.GetY());
        S32 newX = UMFloor(newPosition.GetX());
        tile = map->FUN_004039ac(newX, newY);
        if (tile != NULL) {
            location.SetPosition(newPosition.GetX(), newPosition.GetY(), newPosition.GetZ());
        } else {
            // it doesn't leave the map
            tile = oldTile;
            newPosition.SetX(position.GetX());
            newPosition.SetY(position.GetY());
            location.SetPosition(newPosition.GetX(), newPosition.GetY(), newPosition.GetZ());
        }
        isFlying = newPosition.GetZ() > 0.0f;
        if (!isFlying) {
            unit->FUN_005efd6d(kAnimation5, -1, false);
            if (tile->GetHeight() < 0.0f && unit->GetClass()->GetField_260() != NULL)
                EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(
                    GE3DPoint(newPosition.GetX(), newPosition.GetY(), 0.0f), unit->GetClass()->GetField_260(), NULL);
        }
    } else {
        location.SetOrientationYPR(0.0f, 0.0f, 0.0f);
        tile = oldTile;
        newPosition = position;
        newPosition.SetZ(position.GetZ() - time * 0.5f);
        location.SetPosition(newPosition.GetX(), newPosition.GetY(), newPosition.GetZ());
    }
    if (newPosition.GetZ() < tile->GetHeight()) {
        unit->FUN_0054a55b(0.0f);
        if (tile->GetHeight() >= 0.0f) {
            EEGraphicEffect *explosion = unit->GetClass()->mField_24c;
            if (explosion != NULL)
                EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, explosion, 0, 0, 0, 0);
        }
    }
    unit->FUN_005f043b(location, true);
}

void EEPMHelicopter::FUN_0054d136(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    KEPT angle = unit->GetUnknown220();

    KEPT up = (UMSin(angle) + 1.0f) * 0.5f;
    position.SetZ(position.GetZ() + unit->GetClass()->GetField_358() * up);
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    unit->FUN_005f043b(location, true);
}

// Looks for others in the air around it, until one is near enough
void EEPMHelicopter::FUN_005498c4(EEComplexUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float size = unit->GetClass()->GetInnerCollisionSphere();
    GE3DPoint position(unit->GetLocation().GetPosition());

    float range = size;
    if (size >= kLargeSize)
        range = size * 2.0f;
    range *= 0.5;
    if (range < 0.5)
        range = 0.5f;
    S32 firstX = UMFloor(position.GetX() - range);
    S32 lastX = UMFloor(position.GetX() + range);
    S32 firstY = UMFloor(position.GetY() - range);
    S32 lastY = UMFloor(position.GetY() + range);
    for (S32 x = firstX; x <= lastX; x++) {
        for (S32 y = firstY; y <= lastY; y++) {
            RTSTile *tile = map->GetTile(x, y);
            if (tile != NULL) {
                for (RTSTileUnit *node = tile->mFirstUnit; node != NULL; node = node->mNext) {
                    EEUnit *other = (EEUnit *)node->mUnit;
                    if (other != unit && other->GetComplexUnit() != NULL
                        && other->GetClass()->FUN_006264ed() == true) {
                        EEComplexUnit *complexUnit = ((EEUnit *)node->mUnit)->GetComplexUnit();
                        if (complexUnit->mUnknown2d8 != 0 && complexUnit->mHitPoints > 0
                            && FUN_00549179(unit, complexUnit)) {
                            x = lastX + 1;
                            y = lastY + 1;
                            break;
                        }
                    }
                }
            }
        }
    }
}

// It slows down, and hangs in the air
void EEPMHelicopter::FUN_0054de35(EEComplexUnit *unit)
{
    FUN_0054d136(unit);
    GETransformation location(unit->GetLocation());

    if (unit->GetVelocity() == 0.0f && unit->GetYawVelocity() == 0.0f) {
        GEVector ahead(0.0f, 1.0f, 0.0f);
        GEVector direction;
        location.Apply(ahead, direction);
        float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
        location.SetOrientationYPR(yaw, 0.0f, 0.0f);
    } else {
        GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
        GETransformation newLocation(true);
        GEVector ahead(0.0f, 1.0f, 0.0f);
        GEVector offset;
        float acceleration = unit->FUN_0054a4ca();
        float velocity = unit->GetVelocity();
        float time = gPhysicsThread->GetUnknown8c();
        GEOrientation angularVelocity;
        float yawVelocity;
        float yaw;
        float pitchVelocity;
        float pitch;

        FUN_00548920(unit, yawVelocity, yaw);
        FUN_005480a2(unit, unit->mUnknown188.GetPitch(), 0.0f, pitchVelocity, pitch);
        angularVelocity.SetYaw(yawVelocity);
        angularVelocity.SetPitch(pitchVelocity);
        unit->SetAngularVelocity(angularVelocity);
        newLocation.SetOrientationYPR(yaw, pitch, 0.0f);
        newLocation.SetPosition(0.0f, 0.0f, 0.0f);
        newLocation.SetElement(3, 0, 0.0f);
        newLocation.SetElement(3, 1, 0.0f);
        newLocation.SetElement(3, 2, 0.0f);
        newLocation.SetElement(3, 3, 1.0f);
        float newVelocity = velocity - time * acceleration;
        if (newVelocity < 0.0f)
            newVelocity = 0.0f;
        if (unit->FUN_0046123f() < newVelocity)
            newVelocity = unit->FUN_0046123f();
        unit->FUN_0054a55b(newVelocity);
        ahead.SetY(newVelocity * time);
        newLocation.Apply(ahead, offset);
        position += offset;
        FUN_00549ff3(unit, offset, position, yaw);
        location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
        float shownPitch = FUN_0054b4ea(unit, pitch);
        location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity));
    }
    unit->FUN_005f043b(location, true);
    FUN_0054c45c(unit);
}

// It turns to where its order has it look
void EEPMHelicopter::FUN_0054e0f1(EEComplexUnit *unit)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    EEUGLocation *goal = dynamic_cast<EEUGLocation *>(unit->GetCurrentGoal());
    GETransformation location(true);
    GEOrientation angularVelocity;
    float left;
    float yawVelocity;
    float yaw;
    float pitchVelocity;
    float pitch;

    if (goal != NULL) {
        if (unit->GetVelocity() != 0.0f) {
            FUN_0054de35(unit);
        } else {
            FUN_0054d136(unit);
            location = unit->GetLocation();
            location.SetOrientationYPR(unit->mUnknown188.GetYaw(), unit->mUnknown188.GetPitch(), unit->mUnknown188.GetRoll());
            FUN_005480a2(unit, unit->mUnknown188.GetPitch(), 0.0f, pitchVelocity, pitch);
            location.Apply(ahead, direction);
            float current = UMArcTan2(-direction.GetX(), direction.GetY());
            FUN_00548266(unit, current, goal->GetYaw(), left, yawVelocity, yaw, false);
            angularVelocity.SetYaw(yawVelocity);
            angularVelocity.SetPitch(pitchVelocity);
            unit->SetAngularVelocity(angularVelocity);
            float shownPitch = FUN_0054b4ea(unit, pitch);
            KEPT shownRoll = FUN_0055108f(unit, yawVelocity);
            unit->SetUnknown188(GEOrientation(yaw, pitch, 0.0f));
            location.SetOrientationYPR(yaw, shownPitch, shownRoll);
            unit->FUN_005f043b(location, true);
            FUN_0054c45c(unit);
        }
    }
}
