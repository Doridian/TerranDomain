#include "EEAEMoraleFromMilitaryHeroes.h"

#include "EEComplexUnit.h"

EEAEMoraleFromMilitaryHeroes::EEAEMoraleFromMilitaryHeroes(EEAreaEffectTemplate *areaEffect) : EEAEMorale(areaEffect)
{
}

S32 EEAEMoraleFromMilitaryHeroes::FUN_006640b3()
{
    return mUnit->mHitPoints > 0 ? URound(mUnit->GetUpgrade()->GetLeadership()) : 0;
}
