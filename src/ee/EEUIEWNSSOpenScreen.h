// EEUIEWNSSOpenScreen: the form of WON's search opens (from RTTI). Its code is in EEUIEWonNetEvents.cpp.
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
