#include "ISMouse.h"

#include "InputSystem.h"
#include "TMTimer.h"

ISMouseButton::ISMouseButton(ISMouse *mouse, U32 index, const UWideString &name)
    : mName(name), mMouse(mouse), mIndex(index), mPressTime(0), mJustDoublePressed(false)
{
}

ISMouseButton::~ISMouseButton()
{
}

void ISMouseButton::CheckForDoublePress()
{
    U32 now = TMGetTime();
    if (JustPressed()) {
        if (now - mPressTime < gDoublePressTimeDelta) {
            mPressTime = 0;
            mJustDoublePressed = true;
        } else {
            mJustDoublePressed = false;
            mPressTime = now;
        }
    } else
        mJustDoublePressed = false;
}
