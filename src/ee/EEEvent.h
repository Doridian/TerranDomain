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
    U32 GetEffectCount() const { return mEffectCount; }     // (our name)
    U32 FUN_005bd4cb(U32 index) { return index < mEffectCount ? mEffects[index] : kNoEffect; }

private:
    U32 *mEffects;                                  // their rows
    U32 mEffectCount;
    U32 mValue;

    static EEEvent DAT_0093b1b8[kEventCount];
};

ASSERT_SIZE(EEEvent, 0x10);

// DbEffectRow::type (our names)
enum EEEffectType {
    kEffectButton = 1,
    kEffectAttribute = 2,
    kEffectGraphic = 6,
    kEffectObsolete = 9,                // a technology is obsolete
    kEffectSound15 = 15,
    kEffectSound16,
    kEffectSound17,
    kEffectSound18,
    kEffectReplace = 19,                // units become others
    kEffectSound20 = 20,
    kEffectSound21
};

class EEPlayer;

extern bool DAT_008af394;               // false while a tree goes to an epoch at once

// A technology's event for a player, by his number unless he is given; all its effects.
S32 FUN_005ba072(S32 event, U32 player, S32 technology, EEPlayer *who);

extern DbEffectRow DAT_00919e70[kEffectCount];

inline DbEffectRow *GetEffect(U32 index)        // NULL without (our name)
{
    return index < kEffectCount ? &DAT_00919e70[index] : NULL;
}

// The amount after an effect: it adds, multiplies the base or sets, whichever
// of them isn't 0, in this order.
float FUN_005b9e98(float base, float amount, DbEffectRow *effect);
S32 FUN_005b9ee6(S32 base, S32 amount, DbEffectRow *effect);

#endif
