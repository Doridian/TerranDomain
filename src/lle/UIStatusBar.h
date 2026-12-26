// UIStatusBar: a bar that shows how far something is (lle's exports). Its functions aren't decompiled yet; what they
// do with the fields is from their code.
#ifndef LLE_UISTATUSBAR_H
#define LLE_UISTATUSBAR_H

#include "GEText.h"
#include "UIControl.h"

class LLE_API UIStatusBar : public UIControl {
public:
    UIStatusBar(U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness);
    virtual ~UIStatusBar();

    virtual void ChangeFont(GEFont *font);
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetTabable() const { return false; }

protected:
    virtual S32 MouseLButtonDown() { return 0; }
    virtual S32 MouseLButtonUp() { return 0; }
    virtual S32 MouseMove(const GE2DPoint &) { return 0; }
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }

public:
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    S32 GetCurrentRangeValue() const { return mCurrentRangeValue; }
    GEText *GetGEText() { return mText; }
    S32 GetMaxRange() const { return mMaxRange; }
    S32 GetMinRange() const { return mMinRange; }
    U32 GetRange() const { return mMaxRange - mMinRange; }
    void SetCurrentRangeValue(S32 value);
    void SetFocusedTextColor(const GEColor &color) { mFocusedTextColor = color; }
    void SetRange(U32 least, U32 most);
    void SetStatusBarColor(const GEColor &color) { mBar.SetColor(color); }
    void SetStatusBarOpacity(float opacity) { mBar.SetOpacity(opacity); }
    void SetText(const UWideString &text, GEFont *font);

private:
    GERectangle mTextRectangle;                 // within the border
    GERectangle mCopiedTextRectangle;           // the text is in its middle
    GERhombus mBar;
    GERhombus mCopiedBar;
    GEColor mFocusedTextColor;
    GEText *mText;                              // or 0
    GEText *mCopiedText;
    S32 mCurrentRangeValue;
    S32 mMinRange;
    S32 mMaxRange;
    bool mCopiedHasText;
};

ASSERT_SIZE(UIStatusBar, 0x114);

#endif
