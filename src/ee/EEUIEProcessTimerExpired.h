// EEUIEProcessTimerExpired: the time to build a civilization is over (EEMCivTimerExpired).
#ifndef EE_EEUIEPROCESSTIMEREXPIRED_H
#define EE_EEUIEPROCESSTIMEREXPIRED_H

#include "../lle/UIEvent.h"

class EEUIEProcessTimerExpired : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEProcessTimerExpired, 0xc);

#endif
