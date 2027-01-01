#include "EEPMLand.h"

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
#include "../common/Fixes.h"

static const float kOne = 1.0f;         // a factor somebody tried

void EEPMLand::FUN_0054d7ae(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GETransformation newLocation(true);
    GE3DPoint position(location.GetX(), location.GetY(), 0.0f);
    EEUnitClass *unitClass = unit->GetClass();
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint ground;
    GE3DPoint waypoint;
    GEVector ahead;
    GEVector offset;
    GEOrientation angularVelocity;
    float time = gPhysicsThread->GetUnknown8c();
    float pitch = 0.0f;
    float roll = 0.0f;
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
        newLocation.SetOrientationYPR(yaw, 0.0f, 0.0f);
        newLocation.SetPosition(0.0f, 0.0f, 0.0f);
        newLocation.SetElement(3, 0, 0.0f);
        newLocation.SetElement(3, 1, 0.0f);
        newLocation.SetElement(3, 2, 0.0f);
        newLocation.SetElement(3, 3, 1.0f);
        float velocity = FUN_0054858e(unit, distance, left);
        unit->FUN_0054a55b(velocity);
        ahead.SetY(velocity * time);
        newLocation.Apply(ahead, offset);
        position += offset;
        bool isInside = FUN_00549ff3(unit, offset, position, yaw);
        map->FUN_004c0201(position, ground);
        if (unitClass->mField_1c8 || unitClass->mField_1c9) {
            newLocation.SetPosition(ground.GetX(), ground.GetY(), ground.GetZ());
            if (unitClass->mField_1c8)
                pitch = map->FUN_0051216a(newLocation);
            if (unitClass->mField_1c9)
                roll = map->FUN_00512257(newLocation);
            location.SetOrientationYPR(yaw, pitch, roll);
        } else if (isInside) {
            location = newLocation;
        } else {
            location.SetOrientationYPR(yaw, 0.0f, 0.0f);
        }
        location.SetPosition(ground.GetX(), ground.GetY(), ground.GetZ());
        unit->SetUnknown33f(unitClass->FUN_006213d8(unit, distance));
        unit->FUN_005f043b(location, true);
    }
}

void EEPMLand::FUN_0054da82(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GETransformation newLocation(true);
    GE3DPoint position(location.GetX(), location.GetY(), 0.0f);
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnitClass *unitClass = unit->GetClass();
    GE3DPoint ground;
    GE3DPoint target;
    GEVector ahead;
    GEVector offset;
    GEOrientation angularVelocity;
    EEUnitGoal *goal = unit->GetCurrentGoal();
    EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(goal);
    EEUGCastCalamity *calamity = dynamic_cast<EEUGCastCalamity *>(goal);
    EEUGHealUnit *heal = dynamic_cast<EEUGHealUnit *>(goal);
    float acceleration = unit->FUN_0054a4ca();
    float velocity = unit->GetVelocity();
    float pitch = 0.0f;
    float roll = 0.0f;
    float time = gPhysicsThread->GetUnknown8c();
    float left;
    float yawVelocity;
    float yaw;

    if (attack != NULL) {
        if (attack->mTargetUnit->GetComplexUnit() != NULL) {
            target.SetX(attack->mTargetUnit->GetComplexUnit()->GetX());
            target.SetY(attack->mTargetUnit->GetComplexUnit()->GetY());
        } else {
            target.SetX(attack->mTargetUnit->GetTileX() + 0.5f);
            target.SetY(attack->mTargetUnit->GetTileY() + 0.5f);
        }
    } else if (calamity != NULL) {
        calamity->FUN_0060aaf0(target);
    } else if (heal != NULL) {
        target.SetX(heal->FUN_004a9a9e()->GetX());
        target.SetY(heal->FUN_004a9a9e()->GetY());
    } else {
        goal->FUN_0060aaf0(target);
    }
    target.SetZ(0.0f);
    if (unit->FUN_006178fb()->FUN_0040dd91() == 0)
        FUN_005484d9(unit, position, target, left, yawVelocity, yaw, true);
    else
        FUN_00548920(unit, yawVelocity, yaw);       // the turret turns, not the unit
    angularVelocity.SetYaw(yawVelocity);
    unit->SetAngularVelocity(angularVelocity);
    newLocation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    newLocation.SetPosition(0.0f, 0.0f, 0.0f);
    newLocation.SetElement(3, 0, 0.0f);
    newLocation.SetElement(3, 1, 0.0f);
    newLocation.SetElement(3, 2, 0.0f);
    newLocation.SetElement(3, 3, 1.0f);
    float newVelocity = velocity - kOne * time * acceleration;
    if (newVelocity < 0.0f)
        newVelocity = 0.0f;
    unit->FUN_0054a55b(newVelocity);
    ahead.SetY(newVelocity * time);
    newLocation.Apply(ahead, offset);
    position += offset;
    bool isInside = FUN_00549ff3(unit, offset, position, yaw);
    map->FUN_004c0201(position, ground);
    if (unitClass->mField_1c8 || unitClass->mField_1c9) {
        newLocation.SetPosition(ground.GetX(), ground.GetY(), ground.GetZ());
        if (unitClass->mField_1c8)
            pitch = map->FUN_0051216a(newLocation);
        if (unitClass->mField_1c9)
            roll = map->FUN_00512257(newLocation);
        location.SetOrientationYPR(yaw, pitch, roll);
    } else if (isInside) {
        location = newLocation;
    } else {
        location.SetOrientationYPR(yaw, 0.0f, 0.0f);
    }
    location.SetPosition(ground.GetX(), ground.GetY(), ground.GetZ());
    unit->FUN_005f043b(location, true);
}

void EEPMLand::FUN_0054ddff(EEComplexUnit *unit)
{
    unit->FUN_0054a55b(0.0f);
    unit->mAngularVelocity = GEOrientation(0.0f, 0.0f, 0.0f);
}

void EEPMLand::FUN_0054de35(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GETransformation newLocation(true);
    GE3DPoint position(location.GetX(), location.GetY(), 0.0f);
    EEUnitClass *unitClass = unit->GetClass();
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint ground;
    GEOrientation angularVelocity;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector offset;
    float time = gPhysicsThread->GetUnknown8c();
    float pitch = 0.0f;
    float roll = 0.0f;
    float yawVelocity = unit->mAngularVelocity.GetYaw();
    float yaw;
    float velocity;

    FUN_00548920(unit, yawVelocity, yaw);
    angularVelocity.SetYaw(yawVelocity);
    unit->SetAngularVelocity(angularVelocity);
    newLocation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    newLocation.SetPosition(0.0f, 0.0f, 0.0f);
    newLocation.SetElement(3, 0, 0.0f);
    newLocation.SetElement(3, 1, 0.0f);
    newLocation.SetElement(3, 2, 0.0f);
    newLocation.SetElement(3, 3, 1.0f);
    if (unit->GetVelocity() > 0.0f) {
        velocity = unit->GetVelocity() - unit->FUN_0054a4ca() * kOne * time;
        if (velocity < 0.0f)
            velocity = 0.0f;
        if (unit->FUN_0046123f() < velocity)
            velocity = unit->FUN_0046123f();
    } else {
        velocity = 0.0f;
    }
    unit->FUN_0054a55b(velocity);
    if (yawVelocity != 0.0f || velocity != 0.0f) {
        ahead.SetY(velocity * time);
        newLocation.Apply(ahead, offset);
        position += offset;
        bool isInside = FUN_00549ff3(unit, offset, position, yaw);
        map->FUN_004c0201(position, ground);
        if (unitClass->mField_1c8 || unitClass->mField_1c9) {
            newLocation.SetPosition(ground.GetX(), ground.GetY(), ground.GetZ());
            if (unitClass->mField_1c8)
                pitch = map->FUN_0051216a(newLocation);
            if (unitClass->mField_1c9)
                roll = map->FUN_00512257(newLocation);
            location.SetOrientationYPR(yaw, pitch, roll);
        } else if (isInside) {
            location = newLocation;
        } else {
            location.SetOrientationYPR(yaw, 0.0f, 0.0f);
        }
        location.SetPosition(ground.GetX(), ground.GetY(), ground.GetZ());
        unit->FUN_005f043b(location, true);
    }
}

void EEPMLand::FUN_0054e0f1(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    EEUnitClass *unitClass = unit->GetClass();
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    GEOrientation angularVelocity;
    EEUGLocation *goal = dynamic_cast<EEUGLocation *>(unit->GetCurrentGoal());
    float pitch = 0.0f;
    float roll = 0.0f;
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
            if (unitClass->mField_1c8 || unitClass->mField_1c9) {
                if (unitClass->mField_1c8)
                    pitch = map->FUN_0051216a(location);
                if (unitClass->mField_1c9)
                    roll = map->FUN_00512257(location);
                location.SetOrientationYPR(yaw, pitch, roll);
            }
            unit->FUN_005f043b(location, true);
        }
    }
}

// Where the unit may go of the way it wants to: all of it, or along one axis
// past what is in its way
bool EEPMLand::FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw)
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
                if (unit->GetClass()->mCanEnter[tile->mTerrainType] && !map->IsOnEdge(x, y))
                    isFree = true;
                else
                    isFree = false;
#ifdef PORT
                bool isOpen = isFree;       // for units of its kind
#endif
                for (RTSTileUnit *node = tile->mFirstUnit; isFree && node != NULL; node = node->mNext) {
                    blocker = (EEUnit *)node->mUnit;
                    if (blocker->FUN_006167c7(unit)
                        || (blocker->GetClass()->Slot54() && !blocker->GetComplexUnit()->mUnknown340))
                        isFree = true;
                    else
                        isFree = false;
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
                if (isFree) {
                    tile = NULL;
                } else {
                    if (blocker != NULL && unit->FUN_005ec69d(waypoint) == 0 && x == UMFloor(waypoint.GetX())
                        && y == UMFloor(waypoint.GetY())) {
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
                            tile = map->FUN_004039ac(UMFloor(location.GetX()), y);
                            isFree = tile != NULL;
                            x = UMFloor(location.GetX());
                            hasTriedY = true;
                        } else if (!hasTriedX) {
                            location.SetX(location.GetX() + offset.GetX());
                            location.SetY(location.GetY() - offset.GetY());
                            S32 tileX = UMFloor(location.GetX());
                            S32 tileY = UMFloor(location.GetY());
                            tile = map->GetTile(tileX, tileY);
                            isFree = tile != NULL;
                            x = UMFloor(location.GetX());
                            y = UMFloor(location.GetY());
                            hasTriedX = true;
                        } else {
                            location.SetX(location.GetX() - offset.GetX());
                            x = UMFloor(location.GetX());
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
    if (isGoingOn && (hasTriedY || hasTriedX))
        unit->mCollisionResolutionCount += gPhysicsThread->GetTickTime();
    return isFree;
}

void EEPMLand::FUN_005498c4(EEComplexUnit *unit)
{
    EEPhysicsModel::FUN_005498c4(unit);
}

void EEPMLand::FUN_00549a08(EEComplexUnit *unit)
{
    EEPhysicsModel::FUN_00549a08(unit);
}

void EEPMLand::FUN_00549e61(EEComplexUnit *unit)
{
    EEPhysicsModel::FUN_00549e61(unit);
}
