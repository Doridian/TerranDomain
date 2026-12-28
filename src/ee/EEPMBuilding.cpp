#include "EEPMBuilding.h"

#include "../lle/GE3DPoint.h"
#include "../lle/GETransformation.h"
#include "../lle/GEVector.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEUCGate.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"
#include "EEPhysics.h"

// A ruin tilts and sinks, and shakes
void EEPMBuilding::FUN_0054ddff(EEComplexUnit *unit)
{
    GETransformation location(unit->GetLocation());
    GE3DPoint position(location.GetX(), location.GetY(), location.GetZ());
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction;
    float time = gPhysicsThread->GetUnknown8c();

    if (unit->GetClass()->mIndex != 66) {
        location.Apply(ahead, direction);
        float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
        float pitch = UMArcCos(-direction.GetZ()) - kUMHalfPi;
        pitch += time * 0.07f;
        location.SetOrientationYPR(yaw, pitch, 0.0f);
    }
    position.SetX(position.GetX() + (0.5f - gPhysicsThread->FUN_004446a5()) * 0.01f);
    position.SetY(position.GetY() + (0.5f - gPhysicsThread->FUN_004446a5()) * 0.01f);
    position.SetZ(position.GetZ() - time * 0.13f);
    // no further than its tile
    float x = (float)UMFloor(position.GetX());
    if ((float)UMFloor(unit->GetX()) == x) {
        float y = (float)UMFloor(position.GetY());
        if ((float)UMFloor(unit->GetY()) == y)
            location.SetPosition(position.GetX(), position.GetY(), position.GetZ());
    }
    unit->mModel.SetLocation(location);
    if (unit->GetClass()->GetClassType() == kClassGate) {
        EEUCGate *gate = dynamic_cast<EEUCGate *>(unit->GetClass());
        if (unit->mUnknown1cc == NULL && unit->mUnknown1d0 != NULL) {
            FUN_0054ddff(dynamic_cast<EEUCGate *>(unit->GetClass())->FUN_006030ea(unit));
            FUN_0054ddff(dynamic_cast<EEUCGate *>(unit->GetClass())->FUN_0060310e(unit));
        }
    }
}

// what these do for others doesn't happen to buildings
void EEPMBuilding::FUN_00549a08(EEComplexUnit *)
{
}

void EEPMBuilding::FUN_005498c4(EEComplexUnit *unit)
{
    EEPhysicsModel::FUN_005498c4(unit);
}

void EEPMBuilding::FUN_00549e61(EEComplexUnit *)
{
}
