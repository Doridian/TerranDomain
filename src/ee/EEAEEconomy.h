// EEAEEconomy: what is brought to a building is worth more; EEAEEconomyFromUnits
// by how many citizens are in it.
#ifndef EE_EEAEECONOMY_H
#define EE_EEAEECONOMY_H

#include "EEAreaEffect.h"
#include "EEComplexUnit.h"
#include "EEUnitClass.h"
#include "MinMax.h"

class EEAEEconomy : public EEAreaEffect {
public:
    EEAEEconomy(EEAreaEffectTemplate *areaEffect) : EEAreaEffect(areaEffect) {}
    virtual ~EEAEEconomy() {}
    virtual bool FUN_0066354c(S32 kind, S32 before, S32 *value);
    virtual float FUN_00664160() = 0;                       // how strong it is, 0 to 10
    virtual U32 Slot50() = 0;
};

class EEAEEconomyFromUnits : public EEAEEconomy {
public:
    EEAEEconomyFromUnits(EEAreaEffectTemplate *areaEffect) : EEAEEconomy(areaEffect) {}
    virtual U32 FUN_006635e6() { return (U32)(FUN_00664160() * 10.0f); }
    virtual float FUN_00664160()
    {
        return EE_MIN(EE_MAX(0.0f, mUnit->GetClass()->mField_360), 10.0f);
    }
    virtual U32 Slot50() { return FUN_006635e6(); }
};

ASSERT_SIZE(EEAEEconomyFromUnits, 0x1c);

#endif
