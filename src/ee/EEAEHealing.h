// EEAEHealing: heals units, or repairs them.
#ifndef EE_EEAEHEALING_H
#define EE_EEAEHEALING_H

#include "EEAreaEffect.h"

class EEAEHealing : public EEAreaEffect {
public:
    EEAEHealing(EEAreaEffectTemplate *areaEffect);
    virtual ~EEAEHealing() {}
    virtual bool FUN_006648a8(S32 player, EEComplexUnit *unit, const GE2DPoint &at);
    virtual U32 FUN_006635e6();
    virtual void Slot48(EEComplexUnit *unit, float milliseconds);
};

ASSERT_SIZE(EEAEHealing, 0x1c);

#endif
