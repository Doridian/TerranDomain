// UITextLabel: a text in one line, or in several, broken between words, with a
// scroll bar if there are too many (lle's exports).
#ifndef LLE_UITEXTLABEL_H
#define LLE_UITEXTLABEL_H

#include "GEText.h"
#include "UIControl.h"
#include "UIScrollBar.h"
#include "UWideString.h"

#include <stdlib.h>
#include <vector>

// the names are ours
enum {
    kLabelSingleLine = 0,
    kLabelMultiLine = 1
};

class LLE_API UITextLabel : public UIControl {
public:
    // style is one of the two above. The alignment is GEText's
    UITextLabel(const UWideString &text, GEFont *font, U32 id, const GERectangle &rectangle, UIForm *form, U32 style,
                U32 index, U32 borderThickness);
    virtual ~UITextLabel();

    virtual void ChangeFont(GEFont *font);
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetTabable() const { return false; }

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }

public:
    virtual S32 MouseWheelTurned(S32 lines);
    virtual void SetLocation(const GE2DPoint &location);
    virtual void SetRectangle(const GERectangle &rectangle);

protected:
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 9; }

    virtual void AppendText(const UWideString &text);
    virtual void RecomputeDisplayRange();       // for another size

protected:
    virtual void CheckScrollBar();

public:
    void DeleteArray();                         // all lines
    void DeleteLine(U32 index);
    const GERectangle &GetCopiedTextRectangle() const { return mCopiedTextRectangle; }
    bool GetFitRectToText() const { return mFitRectToText; }
    GEText *GetGEText() const { return mText; }
    U32 GetLineCount() const { return mLines.size(); }
    U32 GetNumberLinesDisplayed() const { return mNumberLinesDisplayed; }
    const UIScrollBar *GetScrollBar() const 
    {
        if (!mIsScrollBarHidden)
            return mScrollBar;
        return 0;
    }
    const GERectangle &GetScrollBarRectangle() const { return mScrollBarRectangle; }
    const UWideString &GetText(U32 line) const { return *mLines[line]; }
    S32 GetTextAsInt(U32 line) const { return atoi(*mLines[line]); }
    const GERectangle &GetTextRectangle() const { return mTextRectangle; }
#ifdef PORT
    void SetWholeRectangle(const GERectangle &rectangle) { mWholeRectangle = rectangle; }
#endif
    bool ScrollBarExists() const { return mScrollBar ? true : false; }
    void SetAlignment(U32 alignment) { mAlignment = alignment; }
    void SetFitRectToText(bool fitRectToText);
    void SetScrollBarBgColor(const GEColor &color)
    {
        if (mScrollBar != 0)
            mScrollBar->SetBgColor(color);
        mScrollBarBgColor = color;
    }
    void SetScrollBarBgOpacity(float opacity)
    {
        if (mScrollBar != 0)
            mScrollBar->SetBgOpacity(opacity);
        mScrollBarBgOpacity = opacity;
    }
    void SetStartingDisplayLine(U32 line)
    {
        if (mScrollBar != 0)
            mScrollBar->SetCurrentRangeValue(line);
    }
    void SetText(const UWideString &text) { SetText(text, true); }
    void SetText(S32 number)
    {
        char digits[52];
        _itoa(number, digits, 10);
        UWideString text(digits);
        SetText(text, true);
    }

protected:
    void SetTextRectangle(const GERectangle &rectangle) { mTextRectangle = rectangle; }

private:
    friend class UIForm;
    friend class UICheckBox;
    friend class UIComboBox;
    friend class UIRadioButton;
    friend class UITriStateCheckBox;
    friend class UIESliderChange;

    void ComputeTextLabelRect();
    U32 ReadLine(const char *text);             // how many characters go into one
    U32 ReadWord(const char *text, char *word); // with what follows it
    void SetText(const UWideString &text, bool replaces);

    std::vector<UWideString *> mLines;
    UWideString *mCopiedLines;                  // those displayed, mNumberLinesDisplayed
    GERectangle mWholeRectangle;                // as it was made
    GERectangle mScrollBarRectangle;            // the right 20 pixels
    GERectangle mTextRectangle;                 // within the border, beside the scroll bar
    GERectangle mCopiedTextRectangle;
    GEColor mScrollBarBgColor;
    float mScrollBarBgOpacity;
    GEText *mCopiedText;
    GEText *mText;                              // for its font, and to measure
    UIScrollBar *mScrollBar;                    // or 0
    U32 mNumberLinesDisplayed;                  // for which there is room
    S32 mCopiedLastLine;                        // -1 without any
    U32 mStyle;
    U32 mAlignment;
    bool mFitRectToText;                        // the control becomes as large as the text
    bool mIsScrollBarHidden;                    // not needed any more
    bool mCopiedHasScrollBar;
    bool mHasNewSize;
};

ASSERT_SIZE(UITextLabel, 0x124);

#endif
