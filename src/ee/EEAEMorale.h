// EEAEMorale: units are hurt less: a tenth for each of its strength, 10 at most.
#ifndef EE_EEAEMORALE_H
#define EE_EEAEMORALE_H

#include "../lle/UFloat.h"
#include "EEAreaEffect.h"
#include "MinMax.h"

class EEAEMorale : public EEAreaEffect {
public:
    EEAEMorale(EEAreaEffectTemplate *areaEffect) : EEAreaEffect(areaEffect) {}
    virtual ~EEAEMorale() {}
    virtual U32 FUN_006635e6() { return FUN_006640b3(); }
    virtual bool FUN_0066354c(S32 kind, S32 before, S32 *value)
    {
        bool result = false;

        if (kind == kAreaValueDamage) {
            S32 strength = FUN_006640b3();
            strength = EE_MAX(0, EE_MIN(10, strength));
            *value = before - URound(before * (strength * (float)(1.0f / 10.0f)));
            result = true;
        }
        return result;
    }
    virtual S32 FUN_006640b3() { return mTemplate->mField_8c; }     // how strong it is
    virtual S32 Slot50() { return FUN_006640b3(); }
};

ASSERT_SIZE(EEAEMorale, 0x1c);

#endif
