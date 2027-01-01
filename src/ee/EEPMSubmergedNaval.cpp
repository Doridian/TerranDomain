#include "EEPMSubmergedNaval.h"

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
#include "EEUGHealUnit.h"
#include "EEUGLocation.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"
#include "RTSTile.h"
#include "UnitFunctions.h"
#include "../common/Spend.h"
#include "../common/Fixes.h"

#define kPi 3.1415927f

static const float kLeastPush = 0.02f;
static const float kLeastPushSpeed = 0.005f;        // in a tick
static const float kLargeSize = 1.0f;               // from which on units hold each other up
static const float kLeastPitch = -0.31415927f;      // of a wreck
static const float kMostPitch = 0.31415927f;

void EEPMSubmergedNaval::FUN_005513ad(EEComplexUnit *unit, GE3DPoint &location)
{
    FUN_0062a4b8(unit, location);
}

void EEPMSubmergedNaval::FUN_0054d7ae(EEComplexUnit *unit)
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
    }
}

void EEPMSubmergedNaval::FUN_0054da82(EEComplexUnit *unit)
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
}

void EEPMSubmergedNaval::FUN_00549a08(EEComplexUnit *unit)
{
    U2DPoint<S32> tile;
    float speed = kLeastPushSpeed / gPhysicsThread->GetUnknown8c();
    bool isFree = false;

    speed = unit->FUN_0046123f() > speed ? unit->FUN_0046123f() : speed;
    float scale = DAT_008abc84;
    KEPT x = unit->GetUnknown230() * scale;
    float y = unit->GetUnknown234() * scale;
    float signX;
    float signY;
    float newX;
    float newY;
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
#ifdef PORT
        // VC6 stores only the sums
        newX = gPhysicsThread->GetUnknown8c() * signX * x + unit->GetX();
        newY = gPhysicsThread->GetUnknown8c() * signY * y + unit->GetY();
#else
        newX = gPhysicsThread->GetUnknown8c() * signX * x;
        newX += unit->GetX();
        newY = gPhysicsThread->GetUnknown8c() * signY * y;
        newY += unit->GetY();
#endif
        tile.SetXY(UMFloor(newX), UMFloor(newY));
        isFree = FUN_0062c7c8(tile, unit);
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
    }
    if (isFree) {
        unit->FUN_005f0252(newX, newY, true);
        if (unit->mCurrentPhysicsAction == kPhysicsAction5 && unit->mUnknown244 >= kLargeSize) {
            unit->mAngularVelocity = GEOrientation(0.0f, 0.0f, 0.0f);
            FUN_0056278e("Collision: Turning Unit %d angular velocity set to %f\n", unit->GetUnitID(),
                         GEOrientation(0.0f, 0.0f, 0.0f));
        }
        unit->mCollisionResolutionCount += gPhysicsThread->GetTickTime();
        GE3DPoint location(unit->GetLocation().GetPosition());
        FUN_005513ad(unit, location);
        unit->FUN_005f033a(location, true);
    }
    unit->SetUnknown230(0.0f);
    unit->SetUnknown234(0.0f);
}

// A wreck goes down
void EEPMSubmergedNaval::FUN_0054ddff(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GEOrientation angularVelocity(unit->mAngularVelocity);
    EEUnitClass *unitClass = unit->GetClass();
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    float time = gPhysicsThread->GetUnknown8c();
    KEPT roll;
    float velocity;
    float newPitch;

    location.Apply(ahead, direction);
    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    KEPT pitch = UMArcCos(-direction.GetZ()) - kUMHalfPi;
    if (yaw >= -0.7853982f && yaw <= 2.3561945f && pitch < kMostPitch) {
        FUN_005480a2(unit, pitch, kMostPitch, velocity, newPitch);
        angularVelocity.SetPitch(velocity);
        pitch = newPitch;
    } else if (pitch > kLeastPitch) {
        FUN_005480a2(unit, pitch, kLeastPitch, velocity, newPitch);
        angularVelocity.SetPitch(velocity);
        pitch = newPitch;
    }
    if (yaw >= -2.3561945f && yaw <= 0.7853982f)
        roll = UMAbs(pitch) * -5.0f;
    else
        roll = UMAbs(pitch) * 5.0f;
    location.SetOrientationYPR(yaw, pitch, roll);
    unit->mAngularVelocity = angularVelocity;
    KEPT part = UMAbs((float)pitch) * (float)(1.0f / kPi);
    position.SetZ(position.GetZ() - part * unitClass->GetSpeed() * time);
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    unit->FUN_005f043b(location, true);
}

// Looks for those in its way on the tiles around it, not in its list
void EEPMSubmergedNaval::FUN_005498c4(EEComplexUnit *unit)
{
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    float size = unit->GetClass()->GetInnerCollisionSphere();
    GE3DPoint position(unit->GetLocation().GetPosition());
    float reach = size;

    if (size >= kLargeSize)
        reach = size + size;
    reach *= 0.5;
    if (reach < 0.5)
        reach = 0.5f;
    S32 fromX = UMFloor(position.GetX() - reach);
    S32 toX = UMFloor(position.GetX() + reach);
    S32 fromY = UMFloor(position.GetY() - reach);
    S32 toY = UMFloor(position.GetY() + reach);
    for (S32 tileX = fromX; tileX <= toX; tileX++) {
        for (S32 tileY = fromY; tileY <= toY; tileY++) {
            RTSTile *tile = map->GetTile(tileX, tileY);
            if (tile != NULL) {
                for (RTSTileUnit *node = tile->mFirstUnit; node != NULL; node = node->mNext) {
                    EEUnit *blocker = (EEUnit *)node->mUnit;
                    EEComplexUnit *other = blocker->GetComplexUnit();
                    if (blocker != unit) {
                        if (other != NULL
                            && (blocker->GetClass()->GetClassType() == kClassSubmergedNaval || blocker->GetClass()->GetClassType() == kClassSeaAnimal)
                            && other->mUnknown2d8 != 0 && other->mHitPoints > 0) {
#ifdef PORT
                            if (IsFixed(kFixLargeUnitsPassTheirOwn) && size >= kLargeSize && unit->IsPassing(other))
                                continue;
#endif
                            bool isDone;
                            if (other->GetClass()->GetInnerCollisionSphere() >= kLargeSize && size >= kLargeSize)
                                isDone = FUN_00548a3c(unit, other);
                            else
                                isDone = FUN_00549179(unit, other);
                            if (isDone) {
                                tileX = toX + 1;
                                tileY = toY + 1;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
}

void EEPMSubmergedNaval::FUN_0054de35(EEComplexUnit *unit)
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

    SPEND(20, kNoItems.size());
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
    }
}

void EEPMSubmergedNaval::FUN_0054e0f1(EEComplexUnit *unit)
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
            unit->FUN_005f043b(location, true);
        }
    }
}

// Where the unit may go of the way it wants to: all of it, or along one axis
// past what is in its way
bool EEPMSubmergedNaval::FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw)
{
    EEUnit *blocker = NULL;
    GE3DPoint waypoint;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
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
        isFree = EEPhysicsModel::FUN_00549ff3(unit, offset, location, yaw);
    location.SetZ(unit->GetLocation().GetZ());
    if (unit->mCurrentPhysicsAction == kPhysicsActionMove)
        FUN_005513ad(unit, location);
    if (isGoingOn)
        unit->mCollisionResolutionCount += gPhysicsThread->GetTickTime();
    return isFree;
}

void EEPMSubmergedNaval::FUN_00549e61(EEComplexUnit *unit)
{
    EEPhysicsModel::FUN_00549e61(unit);
}
