#include "EEPMAirplane.h"

#include "../lle/GE3DPoint.h"
#include "../lle/GEOrientation.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "EEAction.h"
#include "EEActiveGroup.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicObject.h"
#include "EEMap.h"
#include "EEUCAirplane.h"
#include "EEUGAttackUnit.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "ModelPoints.h"
#include "EEPhysics.h"
#include "RTSTile.h"
#include "UnitAIWords.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/EEE2DBattlefieldAmbient.h"
#endif

#define kPi 3.1415927f

static const float kMostPitch = 0.2617994f;         // 15 degrees, of what is shown
static const float kAhead = 5.0f;
static const float kMostAngularVelocity = 0.34906587f;  // 20 degrees
static const float kDown = -1.5707964f;
static const float kSteepest = -1.2566371f;         // of one that falls

const S32 kPhysicsOrder0 = 0;                       // EEComplexUnit::mCurrentPhysicsOrder

const U32 kAnimation5 = 5;

void EEPMAirplane::FUN_0054d7ae(EEComplexUnit *unit)
{
    GEPhysicalModel &model = unit->mModel;
    GETransformation location(model.GetLocation());
    GE3DPoint position;
    GE3DPoint waypoint;
    EEUnitClass *unitClass = unit->GetClass();
    GEVector ahead;
    GEVector offset;
    S32 state = unit->GetState();
    float time = gPhysicsThread->GetUnknown8c();
    GEOrientation angularVelocity;
    KEPT distance;
    float left;
    float yawVelocity;
    float yaw;
    float pitchVelocity;
    float pitch;
    S32 x;
    S32 y;

    if (FUN_0054ba1e(unit) == true) {
        FUN_0054b25a(unit);
        location = model.GetLocation();
    }
    location.GetPosition(position);
    if (IsCarrierKind(unitClass->GetField_344())) {
        // from half its size on the ground up to all of it
        if (position.GetZ() >= unitClass->GetField_1d4()) {
            model.SetScale(unit->mUpgrade->GetField_e8());
        } else if (position.GetZ() >= 0.0f) {
            KEPT part = position.GetZ() / unitClass->GetField_1d4() * 0.5f;
            model.SetScale((part + 0.5f) * unit->mUpgrade->GetField_e8());
        } else {
            model.SetScale(unit->mUpgrade->GetField_e8() * 0.5f);
        }
    }
    location.SetOrientationYPR(unit->mUnknown188.GetYaw(), unit->mUnknown188.GetPitch(), unit->mUnknown188.GetRoll());
    unit->mModel.SetLocation(location);
    if (unit->GetWaypointCount() > 0) {
        unit->FUN_005ec69d(waypoint);
        waypoint.SetZ(unit->GetCruiseAltitude());
        distance = position.DistanceTo(waypoint);
        if (distance < 0.05f) {
            distance = 0.0f;
            position = waypoint;
        }
    } else {
        // straight on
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
    if (state == kStateDescend || state == kStateContinueToDescend) {
        // not into the ground
        U32 tileY = UMFloorUnsigned(position.GetY());
        U32 tileX = UMFloorUnsigned(position.GetX());
        KEPT ground = EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetIsValidTile(tileX, tileY)
                           ? EEWorld::DAT_00918300.GetMap()->mTerrainMesh.GetMeshZ(position.GetX(), position.GetY())
                           : 0.0f;
        if (position.GetZ() < ground)
            position.SetZ(ground);
    }
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    float shownPitch = FUN_0054b4ea(unit, pitch);
#ifdef PORT
    location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity) + unit->mRoll);
#else
    location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity));
#endif
    FUN_0063854f(location, unit, x, y);
    unit->SetUnknown33f(unitClass->FUN_006213d8(unit, distance));
}

// It attacks: flies over its target
void EEPMAirplane::FUN_0054da82(EEComplexUnit *unit)
{
    GEPhysicalModel &model = unit->mModel;
    GETransformation location(model.GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    EEUnitClass *unitClass = unit->GetClass();
    GE3DPoint target;
    GEVector ahead;
    GEVector offset;
    GEOrientation angularVelocity;
    EEUGAttackUnit *attack = dynamic_cast<EEUGAttackUnit *>(unit->GetCurrentGoal());
    float time = gPhysicsThread->GetUnknown8c();
    float left;
    float yawVelocity;
    float yaw;
    float pitchVelocity;
    float pitch;
    S32 x;
    S32 y;

#ifdef PORT
    if (attack != NULL && attack->mTargetUnit == NULL)
        attack = NULL;
#endif
    if (IsCarrierKind(unitClass->GetField_344())) {
        // from half its size on the ground up to all of it
        if (position.GetZ() >= unitClass->GetField_1d4()) {
            model.SetScale(unit->mUpgrade->GetField_e8());
        } else if (position.GetZ() >= 0.0f) {
            KEPT part = position.GetZ() / unitClass->GetField_1d4() * 0.5f;
            model.SetScale((part + 0.5f) * unit->mUpgrade->GetField_e8());
        } else {
            model.SetScale(unit->mUpgrade->GetField_e8() * 0.5f);
        }
    }
    if (attack != NULL) {
        EEUnit *targetUnit = attack->mTargetUnit;
        if (targetUnit->GetComplexUnit() != NULL) {
            target.SetX(targetUnit->GetComplexUnit()->GetX());
            target.SetY(targetUnit->GetComplexUnit()->GetY());
            target.SetZ(unit->GetCruiseAltitude());
        } else {
            target.SetX(targetUnit->GetTileX() + 0.5f);
            target.SetY(targetUnit->GetTileY() + 0.5f);
            target.SetZ(unit->GetCruiseAltitude());
        }
    } else {
        ahead.SetY(kAhead);
        location.Apply(ahead, offset);
        offset.SetZ(0.0f);
        target = position;
        target.SetX(target.GetX() + offset.GetX());
        target.SetY(target.GetY() + offset.GetY());
    }
    float distance = position.DistanceTo(target);
    FUN_005484d9(unit, position, target, left, yawVelocity, yaw, true);
    FUN_005481a6(unit, position, target, distance, pitchVelocity, pitch);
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
#ifdef PORT
    location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity) + unit->mRoll);
#else
    location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity));
#endif
    FUN_0063854f(location, unit, x, y);
}

void EEPMAirplane::FUN_005484d9(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float &left,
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
        if (most > kMostAngularVelocity && unit->GetState() != kStateFaceEnemyUnit)
            most = kMostAngularVelocity;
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

void EEPMAirplane::FUN_0054b25a(EEComplexUnit *unit)
{
    GETransformation location = unit->mUnknown1d4->GetLocation();
    GE3DPoint position;
    EEComplexUnit *carrier = unit->mUnknown1d4;
    GE3DPoint waypoint;
    GE3DPoint start;
    float distance;
    EEUnitClassUpgrade *upgrade = carrier->mUpgrade;
    ModelPoints_00570597 *deck = carrier->FUN_006178fb()->mWeaponMounts[carrier->mAnimation];
    float scale = upgrade->GetField_e8();

    if (deck != NULL && deck->GetCount() != 0) {
        // where its waypoint on the deck is now
        unit->FUN_005ec49b(waypoint, distance);
        unit->GetLocation().GetPosition(position);
        distance = position.DistanceTo(waypoint);
        deck->FUN_004daa16(location, scale);
        deck->GetPoint(2)->FUN_004d4ec4(carrier->mModel.GetFrame(), location, waypoint);
        deck->GetPoint(0)->FUN_004d4ec4(carrier->mModel.GetFrame(), location, start);
        distance = start.DistanceTo(waypoint) - distance;
        FUN_0054bb4d(carrier->GetLocation(), start, unit, distance);
    }
}

S32 EEPMAirplane::FUN_00548645(EEComplexUnit *unit, float distance, float angle)
{
    KEPT carrierVelocity;
    if (unit->mUnknown1d4 != NULL)
        carrierVelocity = unit->mUnknown1d4->GetVelocity();
    else
        carrierVelocity = 0.0f;
    float most = 0.75f * unit->mUpgrade->GetSpeed() + carrierVelocity;
    bool isOfCarrier = IsCarrierKind(unit->GetClass()->GetField_344());

    if ((!isOfCarrier && unit->GetWaypointCount() <= 6) || (isOfCarrier && unit->GetWaypointCount() <= 3)) {
        if (unit->GetState() == kStateDescend || unit->GetState() == kStateContinueToDescend
            || unit->GetState() == kStateBrake || unit->GetState() == kStateContinueToBrake) {
            EEPhysicsModel::FUN_00548645(unit, distance, angle);
            return unit->GetVelocity() > most ? kPhysicsSlower : kPhysicsFaster;
        }
    }
    if (unit->GetState() == kStateTaxi && !isOfCarrier)
        return EEPhysicsModel::FUN_00548645(unit, distance, angle);
    return kPhysicsFaster;
}

KEPT EEPMAirplane::FUN_0054b4ea(EEComplexUnit *unit, float pitch)
{
    if (pitch < 0.0f && (unit->GetState() == kStateDescend || unit->GetState() == kStateContinueToDescend)) {
        KEPT up = -pitch;
        if (up > kMostPitch)
            up = kMostPitch;
        return up;
    }
    return pitch;
}

// It falls, and explodes on the ground
void EEPMAirplane::FUN_0054ddff(EEComplexUnit *unit)
{
    GEPhysicalModel &model = unit->mModel;
    GETransformation location(model.GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    EEUnitClass *unitClass = unit->GetClass();
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    GE3DPoint newPosition;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector offset;
    float time = gPhysicsThread->GetUnknown8c();
    float most = unit->mUpgrade->GetMaxAngularVelocity();
    float angularAcceleration = unit->mUpgrade->GetAngularAcceleration();
    float acceleration = unit->FUN_0054a4ca();
    float velocity = unit->GetVelocity();
    KEPT rollVelocity = unit->mAngularVelocity.GetRoll();
    float pitchVelocity = unit->mAngularVelocity.GetPitch();
    float yawVelocity = unit->mAngularVelocity.GetYaw();
    bool isFlying = position.GetZ() > 0.0f;
#ifdef PORT
    bool isFading = unit->GetState() == kStateFadingOutInSpace;     // into space it goes on as it falls
    isFlying = isFlying || isFading;
#endif
    S32 x;
    S32 y;

    if (IsCarrierKind(unitClass->GetField_344())) {
        // from half its size on the ground up to all of it
        if (position.GetZ() >= unitClass->GetField_1d4()) {
            model.SetScale(unit->mUpgrade->GetField_e8());
        } else if (position.GetZ() >= 0.0f) {
            KEPT part = position.GetZ() / unitClass->GetField_1d4() * 0.5f;
            model.SetScale((part + 0.5f) * unit->mUpgrade->GetField_e8());
        } else {
            model.SetScale(unit->mUpgrade->GetField_e8() * 0.5f);
        }
    }
    RTSTile *oldTile = unit->mTile;
    RTSTile *tile = oldTile;
    location.Apply(ahead, offset);
    float yaw = UMArcTan2(-offset.GetX(), offset.GetY());
    KEPT pitch = UMArcCos(-offset.GetZ()) - kUMHalfPi;
    float roll = unit->GetUnknown220();
    if (isFlying) {
        pitchVelocity -= angularAcceleration * time;
        if (pitchVelocity < -most)
            pitchVelocity = -most;
        pitch += pitchVelocity * time;
        if (pitch < kSteepest)
            pitch = -1.2566371f;
        KEPT rollAcceleration = angularAcceleration * 4.0f;
        most *= 4.0f;
        if (yawVelocity < 0.0f) {
            rollVelocity -= rollAcceleration * time;
            if (rollVelocity < -most)
                rollVelocity = -most;
        } else {
            rollVelocity += rollAcceleration * time;
            if (rollVelocity > most)
                rollVelocity = most;
        }
        roll += rollVelocity * time;
        unit->SetAngularVelocity(GEOrientation(yawVelocity, pitchVelocity, rollVelocity));
        location.SetOrientationYPR(yaw, pitch, roll);
        unit->SetUnknown220(roll);
        velocity += acceleration * time;
        if (velocity > unit->mUpgrade->GetSpeed())
            velocity = unit->mUpgrade->GetSpeed();
        unit->FUN_0054a55b(velocity);
        ahead.SetX(0.0f);
        ahead.SetY(velocity * time);
        location.Apply(ahead, offset);
        newPosition = position;
        newPosition += offset;
        S32 tileY = UMFloor(newPosition.GetY());
        S32 tileX = UMFloor(newPosition.GetX());
        tile = map->GetTile(tileX, tileY);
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
#ifdef PORT
        isFlying = isFlying || isFading;
#endif
        if (!isFlying) {
            unit->FUN_005efd6d(kAnimation5, -1, false);
            if (tile->GetHeight() < 0.0f && unit->GetClass()->GetField_260() != NULL)
                EEWorld::DAT_00918300.GetEffects()->FUN_004fb842(
                    GE3DPoint(newPosition.GetX(), newPosition.GetY(), 0.0f), unit->GetClass()->GetField_260(), NULL);
        }
    } else {
        location.SetOrientationYPR(0.0f, kDown, 0.0f);
        newPosition = position;
        newPosition.SetZ(position.GetZ() - time * 0.5f);
        location.SetPosition(newPosition.GetX(), newPosition.GetY(), newPosition.GetZ());
    }
#ifdef PORT
    if (tile->mTerrainType == kTerrainSpace) {
        FUN_0063854f(location, unit, x, y);
        return;
    }
#endif
    if (newPosition.GetZ() < tile->GetHeight()) {
        unit->FUN_0054a55b(0.0f);
        if (tile->GetHeight() >= 0.0f) {
            EEGraphicEffect *explosion = unit->GetClass()->mField_24c;
            if (explosion != NULL)
                EEWorld::DAT_00918300.GetEffects()->FUN_004fae07(unit, explosion, 0, 0, 0, 0);
#ifdef PORT
            LeaveMarks(unit, newPosition);
#endif
        }
    }
    FUN_0063854f(location, unit, x, y);
}

void EEPMAirplane::FUN_005498c4(EEComplexUnit *unit)
{
}

bool EEPMAirplane::FUN_0054ba1e(EEComplexUnit *unit)
{
    EEComplexUnit *carrier = unit->mUnknown1d4;
    GETransformation location(true);
    GE3DPoint end;
    GE3DPoint waypoint;
    float distance;
    bool result = false;

    if (IsCarrierKind(unit->GetClass()->GetField_344()) && carrier != NULL
        && (unit->GetState() == kStateTaxi || unit->GetState() == kStateBrake) && unit->mClearanceGranted == true) {
        location = carrier->GetLocation();
        U32 animation = carrier->mAnimation;
        ModelPoints_00570597 *deck = carrier->FUN_006178fb()->mWeaponMounts[animation];
        unit->FUN_005ec49b(waypoint, distance);
        if (deck != NULL) {
            deck->FUN_004daa16(location, carrier->mUpgrade->GetField_e8());
            ModelPoint_004d4d8e *point = deck->mPoints[2];
            point->FUN_004d4ec4(carrier->mModel.GetFrame(), location, end);
        } else {
            end.SetX(location.GetX());
            end.SetY(location.GetY());
            end.SetZ(1.0f);
        }
        if (waypoint != end)
            result = true;
    }
    return result;
}

void EEPMAirplane::FUN_0054bb4d(const GETransformation &location, const GE3DPoint &point, EEComplexUnit *unit,
                                float distance)
{
    GEOrientation orientation;
    GETransformation newLocation(location);
    GE3DPoint position;
    GE3DPoint ahead;
    S32 x;
    S32 y;

    ahead.SetY(distance);
    newLocation.SetPosition(point.GetX(), point.GetY(), point.GetZ());
    newLocation.Apply(ahead, position);
    newLocation = unit->mUnknown1d4->GetLocation();
    newLocation.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    FUN_0063854f(newLocation, unit, x, y);
    newLocation.ConvertToOrientation(orientation);
    unit->mUnknown188 = orientation;
    ((EEUCAirplane *)unit->GetClass())->FUN_005fb29a(unit);
}

void EEPMAirplane::FUN_0054de35(EEComplexUnit *unit)
{
    GEPhysicalModel &model = unit->mModel;
    GETransformation location(model.GetLocation());
    GE3DPoint position;
    GETransformation newLocation(true);
    EEUnitClass *unitClass = unit->GetClass();
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector offset;
    float time = gPhysicsThread->GetUnknown8c();
    KEPT yawVelocity = unit->mAngularVelocity.GetYaw();
    float velocity;
    S32 x;
    S32 y;

    if (FUN_0054ba1e(unit) == true) {
        FUN_0054b25a(unit);
        location = model.GetLocation();
    }
    location.GetPosition(position);
    if (IsCarrierKind(unitClass->GetField_344())) {
        // from half its size on the ground up to all of it
        if (position.GetZ() >= unitClass->GetField_1d4()) {
            model.SetScale(unit->mUpgrade->GetField_e8());
        } else if (position.GetZ() >= 0.0f) {
            KEPT part = position.GetZ() / unitClass->GetField_1d4() * 0.5f;
            model.SetScale((part + 0.5f) * unit->mUpgrade->GetField_e8());
        } else {
            model.SetScale(unit->mUpgrade->GetField_e8() * 0.5f);
        }
    }
    location.Apply(ahead, offset);
    KEPT yaw = UMArcTan2(-offset.GetX(), offset.GetY());
    if (yawVelocity < 0.0f) {
        yawVelocity += unit->mUpgrade->GetAngularAcceleration() * time;
        if (yawVelocity > 0.0f)
            yawVelocity = 0.0f;
    } else if (yawVelocity > 0.0f) {
        yawVelocity -= unit->mUpgrade->GetAngularAcceleration() * time;
        if (yawVelocity < 0.0f)
            yawVelocity = 0.0f;
    } else {
        yawVelocity = 0.0f;
    }
    unit->mAngularVelocity = GEOrientation(yawVelocity, 0.0f, 0.0f);
    yaw = yawVelocity * time + yaw;
    newLocation.SetOrientationYPR(yaw, 0.0f, 0.0f);
    newLocation.SetPosition(0.0f, 0.0f, 0.0f);
    newLocation.SetElement(3, 0, 0.0f);
    newLocation.SetElement(3, 1, 0.0f);
    newLocation.SetElement(3, 2, 0.0f);
    newLocation.SetElement(3, 3, 1.0f);
    if (unit->mVelocity > 0.0f) {
        velocity = unit->mVelocity;
        velocity -= unit->FUN_0054a4ca() * time;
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
        newLocation.SetPosition(position.GetX(), position.GetY(), position.GetZ());
        float shownPitch = FUN_0054b4ea(unit, 0.0f);
        newLocation.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity));
        FUN_0063854f(location, unit, x, y);     // where it was, not newLocation
    }
}

// the same code as EEPMSeaAnimal's, which the linker folds
KEPT EEPMAirplane::FUN_0055108f(EEComplexUnit *unit, float velocity)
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
