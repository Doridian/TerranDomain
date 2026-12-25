// EEEvent: what happens when a technology is researched, db\dbevents.dat: a
// list of effects, the rows of db\dbeffects.dat.
#ifndef EE_EEEVENT_H
#define EE_EEEVENT_H

#include <stddef.h>

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "DbRows.h"

class FSFileSpec;

const U32 kEffectCount = 2000;
const U32 kEventCount = 1500;
const U32 kNoEffect = 100000;

class EEEvent {
public:
    EEEvent();
    virtual ~EEEvent();

    static void Create(FSFileSpec &events, FSFileSpec &effects);

    static EEEvent *Get(S32 event)                  // NULL without; one too many pass
    {
        return event >= 0 && event <= (S32)kEventCount ? &DAT_0093b1b8[event] : NULL;
    }
    U32 FUN_005bd4cb(U32 index) { return index < mEffectCount ? mEffects[index] : kNoEffect; }

private:
    U32 *mEffects;                                  // their rows
    U32 mEffectCount;
    U32 mValue;

    static EEEvent DAT_0093b1b8[kEventCount];
};

ASSERT_SIZE(EEEvent, 0x10);

extern DbEffectRow DAT_00919e70[kEffectCount];

// The amount after an effect: it adds, multiplies the base or sets, whichever
// of them isn't 0, in this order.
float FUN_005b9e98(float base, float amount, DbEffectRow *effect);
S32 FUN_005b9ee6(S32 base, S32 amount, DbEffectRow *effect);

#endif
