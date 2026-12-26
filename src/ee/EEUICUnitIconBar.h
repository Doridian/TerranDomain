// EEUICUnitIconBar: the small pictures of the selected units (from RTTI). It isn't decompiled yet: this is
// only what the main form needs of it.
#ifndef EE_EEUICUNITICONBAR_H
#define EE_EEUICUNITICONBAR_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

class EEUICUnitIconBar : public UIControl {
public:
    virtual ~EEUICUnitIconBar();

    void FUN_00644844();                            // fills it anew

    unsigned char mUnknowna0[0xa4];
};

ASSERT_SIZE(EEUICUnitIconBar, 0x144);

#endif
