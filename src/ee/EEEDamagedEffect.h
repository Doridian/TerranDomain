// EEEDamagedEffect: starts the fires and the smoke of a damaged unit, more of
// them the less is left of it, and ends them. Nothing is drawn of this one
// itself. "Empire Earth\\Graphics Thread\\EEEDamagedEffect.cpp".
#ifndef EE_EEEDAMAGEDEFFECT_H
#define EE_EEEDAMAGEDEFFECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UString.h"
#include "EEEffect2D.h"

#include <vector>

const U32 kEffectDamaged = 62;                      // the mKind of these (our name)

const U32 kEffectDamagedEffect = 62;                // the mKind of these (our name)

class EEEDamagedEffect : public EEEffect2D {
public:
    EEEDamagedEffect(EEUnit *unit, EEGraphicEffect *effect);
    EEEDamagedEffect();
    virtual ~EEEDamagedEffect();
    virtual S32 Slot08() { return keseOK; }
    virtual S32 Slot10() { return keseOK; }
    virtual S32 Slot14() { return keseOK; }
    virtual S32 Slot18() { return keseOK; }
    virtual S32 FUN_004f8512(List *lists);
    virtual void Slot2c() {}
    virtual S32 Slot30() { return keseOK; }
    virtual S32 FUN_004f8d38(U32 major, U32 minor, FSFile *file);
    virtual S32 FUN_004f97bc(U32 major, U32 minor, FSFile *file);
    virtual S32 Slot4c();
#ifdef PORT
    void End() { mEnds = true; }                    // (our name)
#endif

private:
    std::vector<U32> mEffects;                      // 54 the numbers of those of its effect's mField_9c
    std::vector<U32> mOtherEffects;                 // 64 and mField_a0, if it has that

#ifdef PORT
    bool mEnds = false;                             // 74 The Art of Conquest's: with the next tick
#endif

    // the name of its data, used by none
    static UString DAT_008d25f8;
};

ASSERT_SIZE(EEEDamagedEffect, 0x74);

#endif
