#include "EEAEHealing.h"

#include "../lle/UFloat.h"
#include "EEComplexUnit.h"
#include "EEUnitClassUpgrade.h"
#include "EEWorld.h"
#include "MinMax.h"

EEAEHealing::EEAEHealing(EEAreaEffectTemplate *areaEffect) : EEAreaEffect(areaEffect)
{
}

bool EEAEHealing::FUN_006648a8(S32 player, EEComplexUnit *unit, const GE2DPoint &at)
{
    bool result = false;

    if (unit->FUN_005edc82())           // it has hit points to get
        result = EEAreaEffect::FUN_006648a8(player, unit, at);
    return result;
}

U32 EEAEHealing::FUN_006635e6()
{
    return mTemplate->mField_8c;
}

// mField_8c is hit points in a second
void EEAEHealing::Slot48(EEComplexUnit *unit, float milliseconds)
{
    S32 before = unit->mHitPoints;
    if (before > 0 && !EEWorld::DAT_00918300.mUnknownba0) {
        S32 more = URound(mTemplate->mField_8c * (milliseconds * (float)(1.0f / 1000.0f)));
        more = EE_MAX(more, 1);
        before += more;
        more = unit->GetUpgrade()->GetHitPoints();
        unit->FUN_00616f30(EE_MIN(before, more));
    }
}
