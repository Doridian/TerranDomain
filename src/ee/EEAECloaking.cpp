#include "EEAECloaking.h"

#include "EEComplexUnit.h"
#include "EEMiniMap.h"
#include "EEUnitClass.h"
#include "EEWorld.h"
#include "UnitFunctions.h"
#ifdef PORT
#include "../aoc/Powers.h"
#endif

EEAECloaking::EEAECloaking(EEAreaEffectTemplate *areaEffect) : EEAreaEffect(areaEffect)
{
}

EEAECloaking::~EEAECloaking()
{
}

void EEAECloaking::FUN_0066353e(EEComplexUnit *unit)
{
    unit->FUN_006635b6(true);
}

bool EEAECloaking::FUN_0066354c(S32 kind, S32 before, S32 *value)
{
    bool result = false;

    if (kind == kAreaValueCloaking) {
        *value = FUN_006635e6();
        result = true;
    }
    return result;
}

void EEAECloaking::FUN_00663565(EEComplexUnit *unit)
{
#ifdef PORT
    if (IsCamouflaged(unit))
        return;
#endif
    bool wasHidden = FUN_00631a70(unit, EEWorld::DAT_00918300.GetOwnPlayer());

    unit->FUN_006635b6(unit->GetClass()->mField_37d);
    if (wasHidden)                      // on the small map it's to be seen again
        DAT_009428a8->FUN_00515d68(unit, kOffTheMap, kOffTheMap, unit->GetTileX(), unit->GetTileY());
}

void EEComplexUnit::FUN_006635b6(bool isCloaked)
{
    if (mUnknown339 != isCloaked)
        mUnknown339 = isCloaked;
    if (!isCloaked && mUnknown33a)
        mUnknown33a = false;
}

U32 EEAECloaking::FUN_006635e6()
{
    return mTemplate->mField_88;
}
