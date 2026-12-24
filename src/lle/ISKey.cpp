#include "ISKey.h"

#include "InputSystem.h"
#include "TMTimer.h"

ISKey::ISKey(ISKeyboard *keyboard, U32 index, const UWideString &name)
    : mName(name), mKeyboard(keyboard), mIndex(index), mPressTime(0), mJustDoublePressed(false)
{
}

ISKey::ISKey(const ISKey *other) : mName(other->GetName())
{
    mKeyboard = other->mKeyboard;
    mIndex = other->mIndex;
    mPressTime = other->mPressTime;
    mJustDoublePressed = other->mJustDoublePressed;
}

ISKey::~ISKey()
{
}

void ISKey::CheckForDoublePress()
{
    U32 now = TMGetTime();
    if (JustPressed()) {
        // longer than for a mouse button
        if (now - mPressTime < gDoublePressTimeDelta + 200) {
            mPressTime = 0;
            mJustDoublePressed = true;
        } else {
            mJustDoublePressed = false;
            mPressTime = now;
        }
    } else
        mJustDoublePressed = false;
}
