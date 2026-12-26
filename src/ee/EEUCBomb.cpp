#include "EEUCBomb.h"

#include "../lle/GETransformation.h"
#include "../lle/UMath.h"
#include "EEComplexUnit.h"
#include "EEPlayer.h"
#include "EEUnitClassUpgrade.h"
#include "UnitFunctions.h"

bool EEUCBomb::FUN_00606109(EEComplexUnit *unit, const GE3DPoint &)
{
    S32 x;
    S32 y;
    GETransformation location = unit->mModel.GetLocation();
    GE3DPoint start = location.GetPosition();
    GEVector ahead(0.0f, 1.0f, 0.0f);
    GEVector direction(0.0f, 0.0f, 0.0f);
    float speed = unit->GetPlayer()->GetUpgrade(unit->mUnknown1c0->GetIndex())->GetUnknownc0();

    location.Apply(ahead, direction);
    float yaw = UMArcTan2(-direction.GetX(), direction.GetY());
    float pitch = UMArcCos(-direction.GetZ()) - kUMHalfPi;
    if (pitch > 0.0f)
        pitch = 0.0f;
    speed = UMCos(pitch) * speed;
    unit->SetFlightTime(0);
    unit->mUnknown188.Set(yaw, pitch, 0.0f);
    unit->FUN_006009e7(start);
    unit->FUN_0054a55b(speed);
    location.SetOrientationYPR(yaw, pitch, 0.0f);
    FUN_0063854f(location, unit, x, y);
    return true;
}

void EEUCBomb::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCProjectile::FUN_00604e69(unit);
}
