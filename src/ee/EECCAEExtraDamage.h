// EECCAEExtraDamage: an EECCAreaEffect whose units take more damage from
// others while they have it.
#ifndef EE_EECCAEEXTRADAMAGE_H
#define EE_EECCAEEXTRADAMAGE_H

#include "EECCAreaEffect.h"

class EECCAEExtraDamage : public EECCAreaEffect {
public:
    EECCAEExtraDamage();
    virtual ~EECCAEExtraDamage();
    virtual bool Slot04(EECalamity *calamity);
    virtual void Slot08(EECalamity *calamity);
    virtual void Slot20(const DbCalamityRow &row);
    virtual void Slot24(EECalamity *calamity);
    virtual S32 Slot38(EECalamity *calamity, float milliseconds);

    S32 mCatchTime;                                             // 48 milliseconds: until mPlaceEffect is over, too
};

ASSERT_SIZE(EECCAEExtraDamage, 0x4c);

#endif
