#include "EEPMProjectile.h"

#include "../lle/GE3DPoint.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEMap.h"
#include "EEPlayer.h"
#include "EEUnitClass.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "EEPhysics.h"
#include "UnitFunctions.h"

inline EEUnitClassUpgrade *GetUpgrade(EEComplexUnit *unit, U32 unitClass)      // (our name)
{
    return unit->GetPlayer()->GetUpgrade(unitClass);
}

// Where it is on its arc, from how long it has flown
void EEPMProjectile::FUN_0054d7ae(EEComplexUnit *unit)
{
    GE3DPoint position(unit->GetX(), unit->GetY(), unit->GetLocation().GetZ());
    GE3DPoint newPosition(unit->mProjectileStart);
    GEVector ahead;
    GEVector offset;
    float gravity = unit->GetClass()->GetAcceleration();
    float pitch = unit->mUnknown188.GetPitch();
    float yaw = unit->mUnknown188.GetYaw();
    float time = unit->mFlightTime * 0.001f;
    float forward = UMCos(pitch);
    float up = UMSin(pitch);
    GETransformation location(true);
    S32 x;
    S32 y;

    unit->SetUnknown118(position);
    // the speed that the unit which shot it gives it, or else its own
    float velocity = GetUpgrade(unit, unit->mUnknown1c0->GetIndex())->mUnknownc0;
    if (velocity <= 0.001f)
        velocity = unit->GetPlayer()->GetUpgrade(unit->GetClass()->GetIndex())->mUnknownc0;
    KEPT forwardVelocity = velocity * forward;
    ahead.SetY(forwardVelocity * time);
    KEPT upVelocity = velocity * up;
    ahead.SetZ(upVelocity * time - time * time * gravity * 0.5f);
    location.SetOrientationYPR(yaw, 0.0f, 0.0f);
    location.SetPosition(0.0f, 0.0f, 0.0f);
    location.SetElement(3, 0, 0.0f);
    location.SetElement(3, 1, 0.0f);
    location.SetElement(3, 2, 0.0f);
    location.SetElement(3, 3, 1.0f);
    location.Apply(ahead, offset);
    newPosition += offset;
    location.SetPosition(newPosition.GetX(), newPosition.GetY(), newPosition.GetZ());
    // it points to where it flies
    ahead.SetY(forwardVelocity);
    ahead.SetZ((float)upVelocity - time * gravity);
    ahead.Normalize();
    pitch = UMArcCos(-ahead.GetZ()) - kUMHalfPi;
    location.SetOrientationYPR(yaw, pitch, 0.0f);
    FUN_0063854f(location, unit, x, y);
}

// It sinks in water, to the ground
void EEPMProjectile::FUN_0054ddff(EEComplexUnit *unit)
{
    GETransformation location = unit->GetLocation();
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GE3DPoint ground;
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    GEVector offset;
    float gravity = unit->GetClass()->GetAcceleration();
    float time = gPhysicsThread->GetUnknown8c();
    float velocity = unit->GetVelocity();
    S32 x;
    S32 y;

    if (position.GetZ() <= 0.0f) {
        EEWorld::DAT_00918300.GetMap()->FUN_004c0201(position, ground);
        if (position.GetZ() > ground.GetZ()) {
            location.Apply(ahead, direction);
            float pitch = UMArcCos(-direction.GetZ()) - kUMHalfPi;
            float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
            KEPT forward = velocity / UMCos(pitch);
            ahead.SetX(0.0f);
            ahead.SetY(forward * 0.1f);
            ahead.SetZ(0.0f);
            location.Apply(ahead, direction);
            offset.SetX(direction.GetX() * time);
            offset.SetY(direction.GetY() * time);
            offset.SetZ(direction.GetZ() * time);
            position += offset;
            location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
            direction.SetZ(direction.GetZ() - time * gravity * 0.2f);
            direction.Normalize();
            const KEPT &theNewPitch = UMArcCos(-direction.GetZ()) - kUMHalfPi;
            KEPT newPitch = theNewPitch;
            KEPT turn = newPitch - pitch;
            newPitch = pitch + turn;
            location.SetOrientationYPR(yaw, newPitch, 0.0f);
            FUN_0063854f(location, unit, x, y);
        }
    }
}
