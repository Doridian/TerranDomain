#include "UIEPolledEvent.h"

#include "ErrorSystem.h"
#include "TMTimer.h"

UIEPolledEvent::UIEPolledEvent(U32 interval)
{
    mTimer = new TMPoll(interval, kTimeMilliseconds, false);
    mTimer->Start();
}

UIEPolledEvent::~UIEPolledEvent()
{
    mTimer->Stop();
    delete mTimer;
}

S32 UIEPolledEvent::ProcessEvent(UIForm *form, UIEntity *entity)
{
    S32 result = keseOK;
    if (mTimer->Poll() > 0)
        result = ProcessPolledEvent(form, entity);
    return result;
}
