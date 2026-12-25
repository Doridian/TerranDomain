// EEEffectManager: the effects there are: projectiles, smoke, fire. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_EEEFFECTMANAGER_H
#define EE_EEEFFECTMANAGER_H

#include "../common/Types.h"

class EEGraphicEffect;
class EEUnit;

class EEEffectManager {
public:
    S32 FUN_004fbeb2(S32 effect);                       // ends one
    void FUN_004fae07(EEUnit *unit, EEGraphicEffect *effect, S32, S32, S32, S32);     // starts one at a unit
};

#endif
