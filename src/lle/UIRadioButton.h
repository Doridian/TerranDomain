// UIRadioButton: one of several, of which one is checked: those next to each
// other in the form are a group (lle's exports).
#ifndef LLE_UIRADIOBUTTON_H
#define LLE_UIRADIOBUTTON_H

#include "UIButton.h"
#include "UITextLabel.h"

class LLE_API UIRadioButton : public UIButton {
public:
    UIRadioButton(U32 id, const UWideString &text, GEFont *font, const GERectangle &rectangle, UIForm *form, U32 index,
                  U32 borderThickness, bool staysPressed, bool isChecked, bool scalesBitmap);
    virtual ~UIRadioButton()
    {
        delete mTextLabel;
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Dereference();
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Dereference();
    }

#ifdef PORT
    virtual void ChangeFont(GEFont *font);          // and the box's size, for the new rectangle
    virtual void StretchPictures(float, float) {}       // they are everybody's
#endif
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetTabable() const { return !mStaysPressed; }
    virtual U32 GetType() const { return kControlRadioButton; }

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();

public:
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo() { UIButton::TabbedTo(); }
    virtual void TabbedFrom() { UIButton::TabbedFrom(); }
    virtual void ButtonUp()
    {
        Check();
        UIButton::ButtonUp();
    }

public:
    virtual void Check();

protected:
    virtual void UnCheck();

public:
    bool GetIsChecked() const { return mIsChecked; }
    UITextLabel *GetTextLabel() const { return mTextLabel; }
    void SetDownCheckedBitmap(GEBitmap *bitmap);
    void SetDownUncheckedBitmap(GEBitmap *bitmap);
    void SetText(const UWideString &text, GEFont *font);
    void SetUpCheckedBitmap(GEBitmap *bitmap);
    void SetUpUncheckedBitmap(GEBitmap *bitmap);

private:
    void RemoveOtherChecks();

    GEBitmap *mOtherNormalBitmap;           // of the state it isn't in, checked or not
    GEBitmap *mOtherPressedBitmap;
    UITextLabel *mTextLabel;                // or 0
    bool mIsChecked;
    bool mHasText;
    bool mStaysPressed;                     // while it's checked
    bool mScalesBitmap;
};

ASSERT_SIZE(UIRadioButton, 0x114);

#endif
