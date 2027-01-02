#include "EEPMSpaceship.h"

#include "Calamities.h"

#include "../common/Edition.h"
#include "../ee/EEActiveGroup.h"
#include "../ee/EEComplexUnit.h"
#include "../ee/EEGraphicObject.h"
#include "../ee/EEMap.h"
#include "../ee/EEPhysics.h"
#include "../ee/EEUGAttackUnit.h"
#include "../ee/EEUGHealUnit.h"
#include "../ee/EEUGLocation.h"
#include "../ee/EEUnitClass.h"
#include "../ee/EEWorld.h"
#include "../ee/EmpireEarth.h"
#include "../ee/RTSTile.h"
#include "../ee/UnitFunctions.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEOrientation.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"

static const float kBlockedTime = 0.33f;            // the part of the time in somebody's way that counts

static const float kLeastRoll = 0.05f;              // of a hit
static const float kMostRoll = 0.2f;

void RockShip(EEUnit *unit)
{
    EEComplexUnit *ship = unit != NULL ? unit->GetComplexUnit() : NULL;

    if (!IsConquest() || ship == NULL || (ship->mClass->mTerrain & kUnitInSpace) == 0 || ship->mHitPoints <= 0
        || ship->FUN_0046123f() <= 0.0f)
        return;
    bool isLeft = gPhysicsThread->mRandom.URandom::Generate() >= 0.5f;
    float roll = gPhysicsThread->mRandom.URandom::Generate(kLeastRoll, kMostRoll);
    roll = ship->mRoll + (isLeft ? -roll : roll);
    ship->mRoll = roll > kMostRoll ? kMostRoll : roll < -kMostRoll ? -kMostRoll : roll;
}

static float GetYaw(const GETransformation &location)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    location.Apply(ahead, direction);
    return UMArcTan2(-direction.GetX(), direction.GetY());
}

void EEPMSpaceship::Advance(EEComplexUnit *unit, float velocity, float yaw)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GEVector ahead(0.0f, velocity * gPhysicsThread->GetUnknown8c(), 0.0f);
    GEVector offset;

    location.SetOrientationYPR(yaw, 0.0f, unit->mRoll);
    unit->FUN_0054a55b(velocity);
    location.Apply(ahead, offset);
    position += offset;
    bool isInside = FUN_00549ff3(unit, offset, position, yaw);
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    if (!isInside)
        location.SetOrientationYPR(yaw, 0.0f, unit->mRoll);
    unit->FUN_005f043b(location, true);
}

void EEPMSpaceship::FUN_0054d7ae(EEComplexUnit *unit)
{
    const GETransformation &location = unit->GetLocation();
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GE3DPoint waypoint;
    float left;
    float yawVelocity;
    float yaw;

    if (unit->FUN_005ec69d(waypoint) != 0)
        return;
    waypoint.SetZ(unit->GetCruiseAltitude());
    float x = waypoint.GetX() - position.GetX();
    float y = waypoint.GetY() - position.GetY();
    float distance = UMFastMath::Sqrt(x * x + y * y);
    if (distance < 0.05f)
        distance = 0.0f;
    FUN_005484d9(unit, position, waypoint, left, yawVelocity, yaw, false);
    unit->SetAngularVelocity(GEOrientation(yawVelocity, 0.0f, 0.0f));
    Advance(unit, FUN_0054858e(unit, distance, left), yaw);
    unit->SetUnknown33f(unit->GetClass()->FUN_006213d8(unit, distance));
    if (unit->GetWaypointCount() > 0) {
        unit->FUN_005ec69d(waypoint);
        unit->SetCruiseAltitude(unit->GetClass()->FUN_00605655(unit, waypoint));
    }
}

// It slows down and turns to what it attacks or heals. A fighter is too fast for that
void EEPMSpaceship::FUN_0054da82(EEComplexUnit *unit)
{
    const GETransformation &location = unit->GetLocation();
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GE3DPoint target;
    EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
    EEUGHealUnit *heal = dynamic_cast<EEUGHealUnit *>(unit->GetCurrentGoal());
    EEComplexUnit *other = attack != NULL && attack->mTargetUnit != NULL ? attack->mTargetUnit->GetComplexUnit() : NULL;
    float left;
    float yawVelocity;
    float yaw;

    if (attack == NULL && heal != NULL)
        other = heal->FUN_004a9a9e()->GetComplexUnit();
    if (other != NULL) {
        target.SetX(other->GetX());
        target.SetY(other->GetY());
    } else if (unit->GetCurrentGoal() != NULL)
        unit->GetCurrentGoal()->FUN_0060aaf0(target);
    target.SetZ(position.GetZ());
    bool isFighter = attack != NULL && other != NULL && other->GetClass()->mClassType == kClassSpaceFighter;
    if (unit->mConquest355 && IsCapitalShip(unit->mClass))
        isFighter = false;                          // the special weapon is the ship's own, without a turret
    if (unit->FUN_006178fb()->FUN_0040dd91() == 0 && !isFighter)
        FUN_005484d9(unit, position, target, left, yawVelocity, yaw, true);
    else
        FUN_00548920(unit, yawVelocity, yaw);       // the turret turns, not the unit
    unit->SetAngularVelocity(GEOrientation(yawVelocity, 0.0f, 0.0f));
    float velocity = unit->GetVelocity() - gPhysicsThread->GetUnknown8c() * unit->FUN_0054a4ca();
    Advance(unit, velocity < 0.0f ? 0.0f : velocity, yaw);
}

void EEPMSpaceship::FUN_0054d136(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());

    location.SetOrientationYPR(GetYaw(location), 0.0f, unit->mRoll);
    unit->FUN_005f043b(location, true);
}

void EEPMSpaceship::FUN_0054de35(EEComplexUnit *unit)
{
    float yawVelocity;
    float yaw;

    FUN_00548920(unit, yawVelocity, yaw);
    unit->SetAngularVelocity(GEOrientation(yawVelocity, 0.0f, 0.0f));
    float velocity = unit->GetVelocity() - unit->FUN_0054a4ca() * gPhysicsThread->GetUnknown8c();
    if (velocity < 0.0f)
        velocity = 0.0f;
    if (unit->FUN_0046123f() < velocity)
        velocity = unit->FUN_0046123f();
    if (yawVelocity != 0.0f || velocity != 0.0f)
        Advance(unit, velocity, yaw);
    else {
        unit->FUN_0054a55b(velocity);
        FUN_0054d136(unit);
    }
}

void EEPMSpaceship::FUN_0054e0f1(EEComplexUnit *unit)
{
    EEUGLocation *goal = dynamic_cast<EEUGLocation *>(unit->GetCurrentGoal());
    GETransformation location(unit->GetLocation());
    float left;
    float yawVelocity;
    float yaw;

    if (goal == NULL)
        return;
    if (unit->GetVelocity() != 0.0f) {
        FUN_0054de35(unit);
        return;
    }
    FUN_00548266(unit, GetYaw(location), goal->GetYaw(), left, yawVelocity, yaw, false);
    unit->SetAngularVelocity(GEOrientation(yawVelocity, 0.0f, 0.0f));
    location.SetOrientationYPR(yaw, 0.0f, unit->mRoll);
    unit->FUN_005f043b(location, true);
}

// As a ship at sea, but others aren't in its way here: they only push it
bool EEPMSpaceship::FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint wanted(location);
    float unused = 0.0f;
    bool isFree = false;

    // all of the way, or along one axis
    for (S32 i = 0; i < 3 && !isFree; i++) {
        location = wanted;
        if (i == 1)
            location.SetX(wanted.GetX() - offset.GetX());
        else if (i == 2)
            location.SetY(wanted.GetY() - offset.GetY());
        U2DPoint<S32> to(UMFloor(location.GetX()), UMFloor(location.GetY()));
        RTSTile *tile = map->GetTile(to.GetX(), to.GetY());
        if (tile == NULL)
            continue;
        if (tile == unit->mTile) {
            isFree = true;
            continue;
        }
        isFree = CAN_ENTER(unit, tile->mTerrainType) && !map->IsOnEdge(to.GetX(), to.GetY());
        if (isFree && unit->GetTileX() != to.GetX() && unit->GetTileY() != to.GetY())
            isFree = FUN_0062c7c8(U2DPoint<S32>(to.GetX(), unit->GetTileY()), unit)
                || FUN_0062c7c8(U2DPoint<S32>(unit->GetTileX(), to.GetY()), unit);
    }
    if (isFree)
        isFree = EEPhysicsModel::FUN_00549ff3(unit, offset, location, unused);
    else {
        location.SetX(wanted.GetX() - offset.GetX());
        location.SetY(wanted.GetY() - offset.GetY());
    }
    unit->mCollisionResolutionCount = unit->GetCollisionResolutionCount() + gPhysicsThread->GetTickTime() * kBlockedTime;
    return isFree;
}
