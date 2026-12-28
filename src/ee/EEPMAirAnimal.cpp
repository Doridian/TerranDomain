#include "EEPMAirAnimal.h"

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

void EEPMAirAnimal::FUN_0054d7ae(EEComplexUnit *unit)
{
    GEPhysicalModel &model = unit->mModel;
    GETransformation location(model.GetLocation());
    GE3DPoint position;
    GE3DPoint waypoint;
    EEUnitClass *unitClass = unit->GetClass();
    GEVector ahead;
    GEVector offset;
    float time = gPhysicsThread->GetUnknown8c();
    GEOrientation angularVelocity;
    float distance;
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
    if (unitClass->GetField_344() == 2) {
        // from half its size on the ground up to all of it
        if (position.GetZ() >= unitClass->GetField_1d4()) {
            model.SetScale(unit->mUpgrade->GetField_e8());
        } else {
            float part = position.GetZ() / unitClass->GetField_1d4() * 0.5f;
            model.SetScale((part + 0.5f) * unit->mUpgrade->GetField_e8());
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
    location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    float shownPitch = FUN_0054b4ea(unit, pitch);
    location.SetOrientationYPR(yaw, shownPitch, FUN_0055108f(unit, yawVelocity));
    FUN_0063854f(location, unit, x, y);
    unit->SetUnknown33f(unitClass->FUN_006213d8(unit, distance));
}

S32 EEPMAirAnimal::FUN_00548645(EEComplexUnit *unit, float distance, float angle)
{
    float carrierVelocity;
    if (unit->mUnknown1d4 != NULL)
        carrierVelocity = unit->mUnknown1d4->GetVelocity();
    else
        carrierVelocity = 0.0f;
    float most = 0.75f * unit->mUpgrade->GetSpeed() + carrierVelocity;
    bool isOfCarrier = unit->GetClass()->GetField_344() == 2;

    if (unit->GetState() == kStateDescend || unit->GetState() == kStateContinueToDescend
        || unit->GetState() == kStateBrake || unit->GetState() == kStateContinueToBrake) {
        EEPhysicsModel::FUN_00548645(unit, distance, angle);
        return unit->GetVelocity() > most ? kPhysicsSlower : kPhysicsFaster;
    }
    if (unit->GetState() == kStateTaxi && !isOfCarrier)
        return EEPhysicsModel::FUN_00548645(unit, distance, angle);
    return kPhysicsFaster;
}

// the same code as EEPMSeaAnimal's, which the linker folds
void EEPMAirAnimal::FUN_005484d9(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float &left,
                                 float &velocity, float &yaw, bool isSideways)
{
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    float time = gPhysicsThread->GetUnknown8c();
    float acceleration = unit->mUpgrade->GetAngularAcceleration();
    float most = unit->mUpgrade->GetMaxAngularVelocity();
    U32 order = unit->mCurrentPhysicsOrder;
    float current = unit->mAngularVelocity.GetYaw();

    if (order == 5) {
        EEPhysicsModel::FUN_005484d9(unit, from, to, left, velocity, yaw, isSideways);
    } else {
        // round and round
        unit->GetLocation().Apply(ahead, direction);
        float currentYaw = UMArcTan2(-direction.GetX(), direction.GetY());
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
