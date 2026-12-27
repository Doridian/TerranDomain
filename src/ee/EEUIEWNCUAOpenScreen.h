// EEUIEWNCUAOpenScreen: the form for a new account of WON's opens (from RTTI). Its code is in EEUIEWonNetEvents.cpp.
#ifndef EE_EEUIEWNCUAOPENSCREEN_H
#define EE_EEUIEWNCUAOPENSCREEN_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EEUIEWNCUAOpenScreen : public UIEvent {
public:
    virtual ~EEUIEWNCUAOpenScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNCUAOpenScreen, 0xc);

#endif
