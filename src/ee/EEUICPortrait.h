// EEUICPortrait: the picture of the selected unit (from RTTI). It isn't decompiled yet: this is only what the status
// box needs of it.
#ifndef EE_EEUICPORTRAIT_H
#define EE_EEUICPORTRAIT_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

class EEUnit;

class EEUICPortrait : public UIControl {
public:
    virtual ~EEUICPortrait();

    void FUN_006428d7(EEUnit *unit);                // shows it, or NULL
    void FUN_0064297d();                            // as it is now

    unsigned char mUnknowna0[0x24];
};

ASSERT_SIZE(EEUICPortrait, 0xc4);

#endif
