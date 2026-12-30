#include "EEPMSeaAnimal.h"

#include "../lle/GE3DPoint.h"
#include "../lle/GEOrientation.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "EEAction.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"

#define kPi 3.1415927f

static const float kMostPitch = 0.43633232f;        // 25 degrees
static const float kLeastHeight = 0.015f;           // from which on it's out of the water

const U32 kEffectSplash = 13;                       // dbgfxeffects: where it falls back into the water

// It jumps out of the water: the way it really goes is in mUnknown188
void EEPMSeaAnimal::FUN_0054d7ae(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position;
    GE3DPoint waypoint;
    GEOrientation angularVelocity;
    EEUnitClass *unitClass = unit->GetClass();
    GEVector ahead;
    GEVector offset;
    const GEOrientation &way = unit->GetUnknown188();
    float time = gPhysicsThread->GetUnknown8c();
    KEPT distance;
    float left;
    float yawVelocity;
    float yaw;
    float pitchVelocity;
    float pitch;
    S32 x;
    S32 y;

    location.GetPosition(position);
    float height = location.GetZ();
    location.SetOrientationYPR(way.GetYaw(), way.GetPitch(), way.GetRoll());
    unit->mModel.SetLocation(location);
    if (unit->GetWaypointCount() > 0) {
        unit->FUN_005ec69d(waypoint);
        distance = position.DistanceTo(waypoint);
        if (distance < 0.05f) {
            distance = 0.0f;
            position = waypoint;
        }
    } else {
        ahead.SetY(1.0f);
        location.Apply(ahead, offset);
        waypoint = position;
        waypoint += offset;
        waypoint.SetZ(unit->GetCruiseAltitude());
        distance = position.DistanceTo(waypoint);
    }
    FUN_005484d9(unit, position, waypoint, left, yawVelocity, yaw, false);
    FUN_005481a6(unit, position, waypoint, distance, pitchVelocity, pitch);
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
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    float shownPitch = FUN_0054b4ea(unit, pitch);
    location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity));
    FUN_0063854f(location, unit, x, y);
    unit->SetUnknown33f(unitClass->FUN_006213d8(unit, distance));
    if (height > 0.0f && position.GetZ() <= 0.0f)
        EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(GE3DPoint(position.GetX(), position.GetY(), 0.0f),
                                                         EEGraphicEffect::FUN_00404c83(kEffectSplash), NULL);
}

KEPT EEPMSeaAnimal::FUN_0054858e(EEComplexUnit *unit, float distance, float angle)
{
    KEPT velocity = unit->GetVelocity();
    float most = unit->FUN_0046123f();
    float acceleration = unit->FUN_0054a4ca();
    float time = gPhysicsThread->GetUnknown8c();
    S32 waypoints = unit->GetWaypointCount();

    if (waypoints > 1 && unit->mWaypoints.front().mLocation.GetZ() > 0.0f && unit->GetLocation().GetZ() < 0.3f) {
        // it gathers speed for a jump
        KEPT factor = (unit->mWaypoints.front().mLocation.GetZ() - unit->GetLocation().GetZ()) * 1.15f;
        if (factor <= 1.0f)
            factor = 1.0f;
        factor += factor;
        most = factor * most;
        acceleration = factor * acceleration;
    }
    switch (FUN_00548645(unit, distance, angle)) {
    default:
        velocity = 0.0f;
        break;
    case kPhysicsSlower:
        velocity -= time * acceleration;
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

void EEPMSeaAnimal::FUN_005484d9(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float &left,
                                 float &velocity, float &yaw, bool isSideways)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    float time = gPhysicsThread->GetUnknown8c();
    float acceleration = unit->mUpgrade->GetAngularAcceleration();
    float most = unit->mUpgrade->GetMaxAngularVelocity();
    U32 order = unit->mCurrentPhysicsOrder;
    KEPT current = unit->mAngularVelocity.GetYaw();

    if (order == 5) {
        EEPhysicsModel::FUN_005484d9(unit, from, to, left, velocity, yaw, isSideways);
    } else {
        // round and round
        unit->GetLocation().Apply(ahead, direction);
        KEPT currentYaw = UMArcTan2(-direction.GetX(), direction.GetY());
        if (order == 0) {
            current -= acceleration * time;
            if (current < -most)
                current = -most;
        } else {
            current += acceleration * time;
            if (current > most)
                current = most;
        }
        left = 0.0f;
        velocity = current;
        yaw = current * time + currentYaw;
    }
}

// What's shown of its pitch: on its way down, its head is still up
KEPT EEPMSeaAnimal::FUN_0054b4ea(EEComplexUnit *unit, float pitch)
{
    if (pitch < 0.0f && (unit->GetState() == kStateDescend || unit->GetState() == kStateContinueToDescend)) {
        KEPT up = -pitch;
        if (up > kMostPitch)
            up = kMostPitch;
        return up;
    }
    return pitch;
}

// It leans into a turn
KEPT EEPMSeaAnimal::FUN_0055108f(EEComplexUnit *unit, float velocity)
{
    KEPT part = velocity / unit->mUpgrade->GetMaxAngularVelocity();

    if (velocity < 0.0f) {
        part += 1.0f - 0.9f;
        if (part > 0.0f)
            part = 0.0f;
    } else {
        part -= 1.0f - 0.9f;
        if (part < 0.0f)
            part = 0.0f;
    }
    part *= (float)(1.0f / 0.9f);
    return part * unit->GetClass()->GetField_1cc();
}

S32 EEPMSeaAnimal::FUN_00548645(EEComplexUnit *unit, float distance, float angle)
{
    float time = gPhysicsThread->GetUnknown8c();
    float acceleration = unit->FUN_0054a4ca();
    float most = unit->FUN_0046123f();
    float velocity = unit->GetVelocity();
    float ahead = distance;
    float slowing = unit->GetClass()->mField_354;
    S32 result;
    float left;

    if (unit->GetWaypointCount() > 1) {
        if (unit->mWaypoints.front().mLocation.GetZ() > 0.0f) {
            // it gathers speed for a jump
            KEPT factor = (unit->mWaypoints.front().mLocation.GetZ() - unit->GetLocation().GetZ()) * 1.15f;
            if (factor <= 1.0f)
                factor = 1.0f;
            factor += factor;
            most = factor * most;
            acceleration = factor * acceleration;
        } else if (unit->GetLocation().GetZ() > kLeastHeight) {
            // and falls
            KEPT factor = (unit->GetLocation().GetZ() - 1.15f) * 1.05f;
            if (factor <= 1.0f)
                factor = 1.0f;
            factor += factor;
            most = factor * most;
            acceleration = factor * acceleration;
        }
    }
    float steps = unit->FUN_0054a521() * gPhysicsThread->GetUnknown88() * velocity;
    KEPT stop = (time * time) * ((steps + 1.0f) * steps * 0.5f) * acceleration;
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
        KEPT slope = EEWorld::DAT_00918300.GetMap()->FUN_0051216a(unit->GetLocation()) * (float)(6.0f / kPi);
        if (slope < 0.0f)
            slope = 0.0f;
        else if (slope > 1.0f)
            slope = 1.0f;
        if (unit->GetVelocity() > (1.0f - slope * slowing) * most)
            result = kPhysicsSlower;
    }
    return result;
}
