// EEAECalamityImmunity and EEAEConversionImmunity: units can't be hurt by a
// calamity, or converted by a priest. Neither does anything itself: who casts
// asks EEAEManager.
#ifndef EE_EEAEIMMUNITY_H
#define EE_EEAEIMMUNITY_H

#include "EEAreaEffect.h"

class EEAECalamityImmunity : public EEAreaEffect {
public:
    EEAECalamityImmunity(EEAreaEffectTemplate *areaEffect) : EEAreaEffect(areaEffect) {}
    virtual ~EEAECalamityImmunity() {}
    virtual bool Slot20() { return true; }
};

ASSERT_SIZE(EEAECalamityImmunity, 0x1c);

class EEAEConversionImmunity : public EEAreaEffect {
public:
    EEAEConversionImmunity(EEAreaEffectTemplate *areaEffect) : EEAreaEffect(areaEffect) {}
    virtual ~EEAEConversionImmunity() {}
    virtual bool Slot20() { return true; }
};

ASSERT_SIZE(EEAEConversionImmunity, 0x1c);

#endif
