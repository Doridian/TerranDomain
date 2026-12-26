#include "EEUCLandPriest.h"

#include "EEComplexUnit.h"
#include "EEPhysicsModel.h"
#include "UnitFunctions.h"

EEUCLandPriest::EEUCLandPriest(DbObjectRow &row)
    : EEUCBasicPriest(row, EEPhysicsModel::Get(kPhysicsModelLand))
{
}

void EEUCLandPriest::FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch)
{
    EEComplexUnit *complexUnit = unit->mComplexUnit;

    EEUnitClass::FUN_0061e737(unit, sound, volume, pan, pitch);
    if (complexUnit != NULL && !FUN_0051f96f(complexUnit))
        *volume = 0.0f;
}

S32 EEUCLandPriest::FUN_00605692()
{
    return mField_1ac;
}

void EEUCLandPriest::FUN_0062113b(EEComplexUnit *unit)
{
    EEUCBasicPriest::FUN_0062113b(unit);
}

void EEUCLandPriest::FUN_00604e69(EEComplexUnit *unit)
{
    EEUCBasicPriest::FUN_00604e69(unit);
}
