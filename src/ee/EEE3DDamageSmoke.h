// EEE3DDamageSmoke: starts its effect's other one again and again on a unit that has
// lost much of its hit points, more often the fewer it has left. "Empire Earth\\Graphics Thread\\".
#ifndef EE_EEE3DDAMAGESMOKE_H
#define EE_EEE3DDAMAGESMOKE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EEE3DSmokeGenerator.h"

const U32 kEffectDamageSmoke = 44;                  // the mKind of these (our name)

class EEE3DDamageSmoke : public EEE3DSmokeGenerator {
public:
    EEE3DDamageSmoke(EEUnit *unit, EEGraphicEffect *effect);
    EEE3DDamageSmoke();
    virtual ~EEE3DDamageSmoke();
    virtual S32 Slot4c();
};

ASSERT_SIZE(EEE3DDamageSmoke, 0x7c);

#endif
