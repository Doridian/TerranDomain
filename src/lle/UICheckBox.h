// UICheckBox: a box to check, with a text at its right (lle's exports).
#ifndef LLE_UICHECKBOX_H
#define LLE_UICHECKBOX_H

#include "UIButton.h"
#include "UITextLabel.h"

class LLE_API UICheckBox : public UIButton {
public:
    // the box is 20 pixels wide and high, or as high as the rectangle
    UICheckBox(U32 id, const UWideString &text, GEFont *font, const GERectangle &rectangle, UIForm *form, U32 index,
               U32 borderThickness, bool scalesBitmap);
    virtual ~UICheckBox() { delete mTextLabel; }

#ifdef PORT
    virtual void ChangeFont(GEFont *font);          // and the box's size, for the new rectangle
    virtual void StretchPictures(float, float) {}       // they are everybody's
#endif
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual U32 GetType() const { return kControlCheckBox; }

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }

public:
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo() { UIButton::TabbedTo(); }
    virtual void TabbedFrom() { UIButton::TabbedFrom(); }
    virtual void ButtonDown();
    virtual void ButtonUp()
    {
        ToggleCheck();
        UIButton::ButtonUp();
    }
    virtual void MouseOver();

public:
    void ChangeWidth(U32 width);
    bool GetIsChecked() const { return mIsChecked; }
    UITextLabel *GetTextLabel() const { return mTextLabel; }
    void SetChecked(bool isChecked);
    void SetDisabled(bool isDisabled);
    void SetText(const UWideString &text, GEFont *font);

protected:
    void ToggleCheck();

    UITextLabel *mTextLabel;                // or 0
    bool mIsChecked;
    bool mHasText;
    bool mScalesBitmap;                     // to the rectangle's height
    bool mIsDisabled;
};

ASSERT_SIZE(UICheckBox, 0x10c);

#endif
