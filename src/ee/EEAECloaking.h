// EEAECloaking: hides units from the enemy.
#ifndef EE_EEAECLOAKING_H
#define EE_EEAECLOAKING_H

#include "EEAreaEffect.h"

class EEAECloaking : public EEAreaEffect {
public:
    EEAECloaking(EEAreaEffectTemplate *areaEffect);
    virtual ~EEAECloaking();
    virtual void FUN_0066353e(EEComplexUnit *unit);
    virtual U32 FUN_006635e6();
    virtual bool FUN_0066354c(S32 kind, S32 before, S32 *value);
    virtual void FUN_00663565(EEComplexUnit *unit);
};

ASSERT_SIZE(EEAECloaking, 0x1c);

#endif
