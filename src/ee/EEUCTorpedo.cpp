#include "EEUCTorpedo.h"

#include "../lle/GETransformation.h"
#include "Class_0052aa81.h"
#include "EEComplexUnit.h"
#include "EEEffectManager.h"
#include "EEGraphicEffect.h"
#include "EEMap.h"
#include "EEUGAttackGround.h"
#include "EEWorld.h"
#include "UnitAIWords.h"

// Whether it's on the ground: it goes off there
bool EEUCTorpedo::FUN_00605c01(EEComplexUnit *unit)
{
    GE3DPoint location(0.0f, 0.0f, 0.0f);
    GE3DPoint ground(0.0f, 0.0f, 0.0f);
    bool result = false;

    unit->FUN_00616b0c(location);
    EEWorld::DAT_00918300.GetMap()->FUN_004c0201(location, ground);
    if (location.GetZ() <= ground.GetZ() && ground.GetZ() >= 0.0f) {
        unit->FUN_005f05bd(new EEUGAttackGround(ground, false), false, 0);
        result = true;
    }
    return result;
}

S32 EEUCTorpedo::FUN_0061b677(EEComplexUnit *unit, U32 trigger)
{
    S32 result = 0;

    switch (trigger) {
    case kTriggerProjectileHitGround:
        if (FUN_00605c01(unit))
            result = 1;
        break;
    case kTriggerProjectileHitWater:
        break;
    default:
        result = EEUCMissile::FUN_0061b677(unit, trigger);
        break;
    }
    return result;
}

// Not out of the water
void EEUCTorpedo::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCMissile::FUN_00604e69(unit);
    if (unit->mModel.GetLocation().GetZ() > 0.0f) {
        GETransformation place(true);
        place = unit->mModel.GetLocation();
        place.SetZ(0.0f);
        unit->FUN_005f043b(place, true);
    }
}

void EEUCTorpedo::FUN_00606844(EEComplexUnit *unit)
{
    if (mField_25c != NULL && unit->mHitPoints != 0 && (U32)mField_25c->mField_e4 <= DAT_00918ea8.mValues.mEffectDetail)
        FUN_00624d47(unit);
}

bool EEUCTorpedo::FUN_00605e0c(EEComplexUnit *unit)
{
    return false;
}
