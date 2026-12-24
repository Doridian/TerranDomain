// UIEPolledEvent: an event that happens again and again, but no more often than
// an interval (lle's exports). For a form's update.
#ifndef LLE_UIEPOLLEDEVENT_H
#define LLE_UIEPOLLEDEVENT_H

#include "UIEvent.h"

class TMPoll;

class LLE_API UIEPolledEvent : public UIEvent {
public:
    UIEPolledEvent(U32 interval);       // in milliseconds
    virtual ~UIEPolledEvent();

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

protected:
    // when the interval has passed. Not exported, nothing in lle or ee has a
    // name for it: this one is ours
    virtual S32 ProcessPolledEvent(UIForm *form, UIEntity *entity) = 0;

public:
    TMPoll *GetTimer() const { return mTimer; }

private:
    TMPoll *mTimer;
};

ASSERT_SIZE(UIEPolledEvent, 0x10);

#endif
