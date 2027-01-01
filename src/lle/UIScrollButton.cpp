#include "UIScrollButton.h"

#include "UISlider.h"
#ifdef PORT
#include "../common/Look.h"
#endif

#ifdef PORT
#define kScrollButtonSize ((int)LookGetTextSize(20))
#else
enum {
    kScrollButtonSize = 20
};
#endif

UIScrollButton::UIScrollButton(U32 id, GEBitmap *normal, GEBitmap *pressed, const GE2DPoint &location, UIForm *form,
                               UISlider *slider, U32 isDecrement, U32 index)
    : UIButton(id, normal, 0, pressed,
               GERectangle(location, GE2DPoint(location.GetX() + (kScrollButtonSize - 1),
                                               location.GetY() + (kScrollButtonSize - 1))),
               form, index, 0)
{
    mIsDecrement = isDecrement;
    mSlider = slider;
    mDelayTimer = new TMPoll(500, 0, 0);
    mRepeatTimer = new TMPoll(100, 0, 0);
}

void UIScrollButton::ButtonDown()
{
    bool scrolls = false;
    if (mDelayTimer->GetIsRunning()) {
        if (mDelayTimer->Poll()) {
            mRepeatTimer->Start();
            mDelayTimer->Stop();
            scrolls = true;
        }
    } else if (mRepeatTimer->GetIsRunning()) {
        if (mRepeatTimer->Poll())
            scrolls = true;
    } else {
        mDelayTimer->Start();
        scrolls = true;
    }
    if (scrolls)
        mSlider->SetCurrentRangeValue(mSlider->GetCurrentRangeValue() + (mIsDecrement ? -1 : 1));
    UIButton::ButtonDown();
}
