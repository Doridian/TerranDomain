// UIBlinkingButton: a button that fades in and out (lle's exports).
#ifndef LLE_UIBLINKINGBUTTON_H
#define LLE_UIBLINKINGBUTTON_H

#include "TMTimer.h"
#include "UIButton.h"

class LLE_API UIBlinkingButton : public UIButton {
public:
    // a blink's half in ms, 50 to 5000; 0 for 250
    UIBlinkingButton(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GERectangle &rectangle,
                     UIForm *form, U32 index, U32 borderThickness, U32 blinkTime);

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

    bool GetIsBlinking() { return mIsBlinking; }
    void SetIsBlinking(bool isBlinking);

private:
    TMPoll mTimer;
    U32 mIsFadingOut;
    U32 mBlinkTime;
    float mPressedBitmapOpacity;                // as they were before it blinked
    float mNormalBitmapOpacity;
    float mBgOpacity;
    float mOldBorderOpacity;
    bool mWasAlwaysDirty;
    bool mNeedsOpacities;
    bool mIsBlinking;
};

ASSERT_SIZE(UIBlinkingButton, 0x148);

#endif
