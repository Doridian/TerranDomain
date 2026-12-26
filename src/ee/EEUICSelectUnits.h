// EEUICSelectUnits: the part of the main form where the world is shown, and
// where units are selected with the mouse (from RTTI). It isn't decompiled yet:
// this is only what the graphics need of it.
#ifndef EE_EEUICSELECTUNITS_H
#define EE_EEUICSELECTUNITS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"
#include "../lle/UIControl.h"

class EEUICSelectUnits : public UIControl {
public:
    // (our names)
    bool GetIsSelecting() const { return mIsSelecting; }
    const GERectangle &GetSelection() const { return mSelection; }

    GERectangle mSelection;                     // a0 that the player draws
    unsigned char mUnknownb0[0x20];
    bool mUnknownd0;                            // d0
    bool mIsSelecting;                          // d1 whether he does (our name)
};

ASSERT_SIZE(EEUICSelectUnits, 0xd4);

// The same in the scenario editor, for a trigger's units
class EESEUICTriggerSelectUnits : public EEUICSelectUnits {
public:
    unsigned char mUnknownd4[4];
};

ASSERT_SIZE(EESEUICTriggerSelectUnits, 0xd8);

#endif
