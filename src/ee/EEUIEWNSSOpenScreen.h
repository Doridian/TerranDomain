// EEUIEWNSSOpenScreen: the form of WON's search opens (from RTTI). It isn't decompiled yet:
// this is only what makes one.
#ifndef EE_EEUIEWNSSOPENSCREEN_H
#define EE_EEUIEWNSSOPENSCREEN_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EEUIEWNSSOpenScreen : public UIEvent {
public:
    virtual ~EEUIEWNSSOpenScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNSSOpenScreen, 0xc);

#endif
