// EEEffectManager: the effects there are: projectiles, smoke, fire. It isn't
// decompiled yet: this is only what units need of it.
#ifndef EE_EEEFFECTMANAGER_H
#define EE_EEEFFECTMANAGER_H

#include "../common/Types.h"
#include "../lle/FSRestorable.h"
#include "../lle/U2DPoint.h"

class EEEffect;
class EEGraphicEffect;
class EEComplexUnit;
class EEUnit;
class GE3DPoint;
class GETransformation;

extern U32 DAT_0091941c;                        // how much detail of effects is shown: their mField_e4 is at most this

class EEEffectManager : public FSRestorable {
public:
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 RepairPointers(U32 major, U32 minor);
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEEffectManager();
    virtual void FUN_004fc92e(EEUnit *unit, EEUnit *other);     // another in the place of a unit

    void FUN_004fbe75();                                // ends them all
    void FUN_004fc94e();                                // a tick
    void FUN_004fc9c7(S32 left, S32 top, S32 right, S32 bottom);    // the ground there has changed, for each of them
    EEEffect *FUN_004fbe3e(S32 effect);                 // by its id, or NULL
    S32 FUN_004fbeb2(S32 effect);                       // ends one
    S32 FUN_004fae07(EEUnit *unit, EEGraphicEffect *effect, S32 *id, S32, S32, S32);     // starts one at a unit
    S32 FUN_004fb4df(EEComplexUnit *unit, EEUnit *target, EEGraphicEffect *effect, S32 *id);    // from one to another
    S32 FUN_004fb6d4(EEUnit *unit, const GE3DPoint &target, EEGraphicEffect *effect, S32 *id, S32);  // to a place
    S32 FUN_004fb842(const GE3DPoint &location, EEGraphicEffect *effect, S32 *id);              // at a place
    S32 FUN_004fbd2a(const std::vector<U2DPoint<S32> > &tiles, EEGraphicEffect *effect, S32 *id);      // on some tiles
    S32 FUN_004fbb11(const GETransformation &location, EEGraphicEffect *effect, S32 *id);
    S32 FUN_004fbc68(const GE3DPoint &from, const GE3DPoint &to, EEGraphicEffect *effect, S32 *id);    // from place to place
};

#endif
