// EEUIBSavedGroup: the button of a group that was saved with a number (from RTTI).
// It isn't decompiled yet: this is only what the interface needs of it.
#ifndef EE_EEUIBSAVEDGROUP_H
#define EE_EEUIBSAVEDGROUP_H

#include "../common/StaticAssert.h"
#include "../lle/UIButton.h"

class EEUIBSavedGroup : public UIButton {
public:
    virtual ~EEUIBSavedGroup();

    void FUN_0063f9c6();                        // the group has changed

    unsigned char mUnknown104[0x14];
};

ASSERT_SIZE(EEUIBSavedGroup, 0x118);

#endif
