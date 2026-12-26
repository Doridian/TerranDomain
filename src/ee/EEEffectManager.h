// EEEffectManager: the effects there are: projectiles, smoke, fire. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_EEEFFECTMANAGER_H
#define EE_EEEFFECTMANAGER_H

#include "../common/Types.h"
#include "../lle/FSRestorable.h"

class EEGraphicEffect;
class EEUnit;
class GE3DPoint;

class EEEffectManager : public FSRestorable {
public:
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 RepairPointers(U32 major, U32 minor);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEEffectManager();
    virtual void FUN_004fc92e(EEUnit *unit, EEUnit *other);     // another in the place of a unit

    void FUN_004fbe75();                                // ends them all
    void FUN_004fc94e();                                // a tick
    S32 FUN_004fbeb2(S32 effect);                       // ends one
    S32 FUN_004fb842(const GE3DPoint &location, EEGraphicEffect *effect, S32 *id);              // at a place
    void FUN_004fae07(EEUnit *unit, EEGraphicEffect *effect, S32, S32, S32, S32);     // starts one at a unit
};

#endif
