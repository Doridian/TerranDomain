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
const U32 kNoEventEffect = 100000;

class EEPlayer;

class EEEvent {
public:
    EEEvent();
    virtual ~EEEvent();

    // Reads both files. The original has no return: what it returns is what the last
    // Read did.
    static S32 Create(FSFileSpec &events, FSFileSpec &effects);
    static void FUN_005b9fe0();                     // lets go of four graphics that there aren't

    static EEEvent *Get(S32 event)                  // NULL without; one too many pass
    {
        return event >= 0 && event <= (S32)kEventCount ? &DAT_0093b1b8[event] : NULL;
    }
    U32 GetEffectCount() const { return mEffectCount; }     // (our name)
    U32 FUN_005bd4cb(U32 index) { return index < mEffectCount ? mEffects[index] : kNoEventEffect; }

private:
    friend S32 FUN_005ba072(S32 event, U32 player, S32 technology, EEPlayer *who);

    U32 *mEffects;                                  // their rows
    U32 mEffectCount;
    U32 mValue;

    static EEEvent DAT_0093b1b8[kEventCount];
};

ASSERT_SIZE(EEEvent, 0x10);

// DbEffectRow::type (our names)
enum EEEffectType {
    kEffectButton = 1,                  // another button for a technology
    kEffectAttribute = 2,               // a number of a class: EEEffectAttribute
    kEffectGraphic = 6,
    kEffectArea = 7,                    // nothing any more
    kEffectResearch = 8,                // another technology is researched
    kEffectObsolete = 9,                // a technology is obsolete
    kEffectResearchNow = 10,            // one is, whatever the tree says
    kEffectSound = 11,                  // a sound, once
    kEffectUnknown12 = 12,              // the graphic goes into the tree's mUnknown4f4
    kEffectUnknown13,
    kEffectUnknown14,
    kEffectSound15 = 15,
    kEffectSound16,
    kEffectSound17,
    kEffectSound18,
    kEffectReplace = 19,                // units become others
    kEffectSound20 = 20,
    kEffectSound21
};

// DbEffectRow::attribute, of the classes that the row names (our names)
enum EEEffectAttribute {
    kAttributeAttack = 1,
    kAttributeReloadTime = 2,
    kAttributeRange = 3,
    kAttributeLineOfSight = 4,
    kAttributeAreaEffect = 5,
    kAttributeHitPoints = 6,
    kAttributeSpeed = 9,
    kAttributeFlightTime = 10,
    kAttributeLeadership = 11,
    kAttributeArmor0 = 16,
    kAttributeArmor2,
    kAttributeArmor1,
    kAttributeArmor3,
    kAttributeArmor5,
    kAttributeArmor4,
    kAttributePlayer23 = 23,            // the player's, no class's
    kAttributeTime0 = 26,
    kAttributeTime1,
    kAttributeTime2,
    kAttributeTime3,
    kAttributeTime4 = 31,
    kAttributeTime5,
    kAttributeTime6,
    kAttributeConvertPriest = 36,
    kAttributeConvertBuilding,
    kAttributePlayer38,                 // these two the player's
    kAttributePlayer39,
    kAttributeAreaEffects,              // the area effects it has
    kAttribute41,                       // field_38c
    kAttributeTerrain,                  // The Art of Conquest's: whether it can be on the terrain field_3c
    kAttributeRegeneration,
    kAttributePower,
    kAttributeName                      // a string of Language.dll
};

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
KEPT FUN_005b9e98(float base, float amount, DbEffectRow *effect);
S32 FUN_005b9ee6(S32 base, S32 amount, DbEffectRow *effect);

#endif
