// UIScrollButton: a scroll bar's button, that goes on while it's held (lle's
// exports).
#ifndef LLE_UISCROLLBUTTON_H
#define LLE_UISCROLLBUTTON_H

#include "TMTimer.h"
#include "UIButton.h"

class UISlider;

class LLE_API UIScrollButton : public UIButton {
private:
    friend class UIScrollBar;

    // 20 pixels wide and high
    UIScrollButton(U32 id, GEBitmap *normal, GEBitmap *pressed, const GE2DPoint &location, UIForm *form,
                   UISlider *slider, U32 isDecrement, U32 index);
    virtual ~UIScrollButton()
    {
        delete mRepeatTimer;
        delete mDelayTimer;
    }

    virtual bool GetTabable() const { return false; }
    virtual S32 UpdateKeyboard() { return 0; }
    virtual void ButtonDown();
    virtual void ButtonUp()
    {
        mRepeatTimer->Stop();
        mDelayTimer->Stop();
        UIButton::ButtonUp();
    }

    U32 mIsDecrement;
    UISlider *mSlider;
    TMPoll *mRepeatTimer;                       // of 0.1 s
    TMPoll *mDelayTimer;                        // of 0.5 s, before it repeats
};

ASSERT_SIZE(UIScrollButton, 0x114);

#endif
