// UIScrollBar: a slider between two buttons (lle's exports).
#ifndef LLE_UISCROLLBAR_H
#define LLE_UISCROLLBAR_H

#include "UIControl.h"
#include "UIScrollButton.h"
#include "UISlider.h"

class LLE_API UIScrollBar : public UIControl {
public:
    // 20 pixels wide; style is the slider's
    UIScrollBar(U32 id, const GE2DPoint &location, float length, U32 style, UIForm *form, U32 index,
                U32 borderThickness);
    virtual ~UIScrollBar();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetTabable() const { return false; }
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }
    virtual void SetBgColor(const GEColor &color) { mSlider->SetBgColor(color); }
    virtual void SetBgOpacity(float opacity) { mSlider->SetBgOpacity(opacity); }
    virtual void SetLocation(const GE2DPoint &location);
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}
    virtual S32 UpdateKeyboard() { return 0; }

    void DecrementByPageSize() { mSlider->DecrementByPageSize(); }
    const UIScrollButton *GetDecrementButton() { return mDecrementButton; }
    const UIScrollButton *GetIncrementButton() { return mIncrementButton; }
    const UISlider *GetSlider() const { return mSlider; }
    void IncrementBy(S32 amount);
    void IncrementByPageSize() { mSlider->IncrementByPageSize(); }
    void SetCurrentRangeValue(U32 value) { mSlider->SetCurrentRangeValue(value); }
    void SetPageSize(U32 size) { mSlider->SetPageSize(size); }
    void SetRange(U32 min, U32 max) { mSlider->SetRange(min, max); }

protected:
    UIScrollButton *mIncrementButton;           // at the bottom or right
    UIScrollButton *mDecrementButton;
    UISlider *mSlider;
    bool mIsIncrementHeld;                      // by the mouse
    bool mIsDecrementHeld;
    bool mIsSliderHeld;
};

ASSERT_SIZE(UIScrollBar, 0xb0);

#endif
