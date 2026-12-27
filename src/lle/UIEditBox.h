// UIEditBox: a control to write text in, of one line or several, with the
// clipboard and the system's input method (lle's exports).
#ifndef LLE_UIEDITBOX_H
#define LLE_UIEDITBOX_H

#include "GEText.h"
#include "UIControl.h"
#include "UIScrollBar.h"
#include "UString.h"
#include "UWideString.h"

#include <stdlib.h>
#include <vector>

class GELine;
class TMPoll;

class LLE_API UIEditBox : public UIControl {
public:
    // maxCharacters counts for a single line. isNumeric lets only digits in
    UIEditBox(U32 id, GEFont *font, U32 maxCharacters, bool isNumeric, const GERectangle &rectangle, UIForm *form,
              U32 index, U32 borderThickness, bool isMultiLine, bool isPasswordBox);
    virtual ~UIEditBox();

    virtual void AddIMEResultString(const UWideString &text);
    virtual S32 ChangeIMECompositionString(const UWideString &text, const UString &attributes, U32 caret);
    virtual void ChangeFont(GEFont *font);
    virtual S32 CloseIMECompositionString();
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetIMEEnabled() const { return mIsIMEOpen; }

protected:
    friend class UIComboBox;

    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseLButtonDoublePressed();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }

public:
    virtual S32 OpenIMECompositionString();
    virtual void ReleaseCapturedKeyboard();
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo();
    virtual void TabbedFrom();

public:
    virtual S32 UpdateKeyboard();
    virtual S32 UpdateTranslatedKey(const char *character, short repeatCount);

protected:
    virtual void ButtonDown() { SetDirty(true); }
    virtual void ProcessEnterKey();

public:
    // the caret under a point: its line, and the character it's before
    void CalculateCaretFromMouseLocation(U32 &line, S32 &index, const GE2DPoint &location) const;
    void ChangeWidth(U32 width);
    void Copy();
    void Cut();
    void DeleteSelectedText();
    void DeleteText(U32 firstIndex, U32 firstLine, U32 lastIndex, U32 lastLine);
    void DeleteText();                              // all of it
    void GetAllText(UWideString &text) const
    {
        U32 length = mLines[mLines.size() - 1].GetLength();
        GetText(0, mLines.size() - 1, 0, length, text);
    }
    void GetCaretLocation(GE2DPoint &location) const { GetLocationFromIndex(mCaretIndex, mCaretLine, location); }
    bool GetCursorOn() const { return mCursorOn; }
    GEText *GetGEText() const { return mText; }
    bool GetIsPasswordBox() const { return mIsPasswordBox; }
    bool GetIsTextSelected() const { return mIsTextSelected; }
    const char *GetLine(U32 line) const { return mLines[line]; }    // (our name) GetText, where the game has it inline
    U32 GetLineCount() const { return mLines.size(); }
    const UWideString *GetLines() const { return &mLines[0]; }      // (our name)
    void GetSelectedText(UWideString &text) const;
    void GetSelectedTextIndices(U32 &first, U32 &last) const
    {
        first = mSelectionIndex;
        last = mCaretIndex;
    }
    S32 GetStartingDisplayIndex() const { return mStartingDisplayIndex; }
    const char *GetText(U32 line) const { return mLines[line]; }    // the game mostly calls its import
    S32 GetTextAsInt(U32 line) const { return atoi(mLines[line]); }
    void Paste();
    void SelectText();                              // all of it
    void SelectText(U32 caretIndex, U32 otherIndex, U32 caretLine, U32 otherLine);
    void SetCaretLocation(U32 index, U32 line);
    void SetCharScroll(U32 count) { mCharScroll = count; }
    void SetCursorColor(const GEColor &color) { mCursorColor = color; }
    void SetIMETextColor(const GEColor &color) { mIMETextColor = color; }
    void SetIsPasswordBox(bool isPasswordBox)       // only for a single line
    {
        if (mIsSingleLine)
            mIsPasswordBox = isPasswordBox;
        else
            mIsPasswordBox = false;
    }
    void SetSelectedBgColor(const GEColor &color) { mSelectedBgColor = color; }
    void SetText(const UWideString &text);
    void SetText(U32 number)
    {
        char digits[52];
        _itoa(number, digits, 10);
        UWideString text(digits);
        SetText(text);
    }

private:
    const char *AddChar(const char *text);          // at the caret; what didn't fit
    void BackSpaceChar();
    void CheckScrollBar();
    void ComputeCaretLocation(bool setsUpDownOffset);
    void ComputeDrawingIndex();
    void DecrementCaretPos();
    void DeleteChar();                              // the one after the caret
    void DeleteLine(U32 line);
    void GetLocationFromIndex(U32 index, U32 line, GE2DPoint &location) const;
    void GetSelectedTextRectangle(U32 line, U32 first, U32 last, GERectangle &rectangle) const;
    void GetText(U32 firstLine, U32 lastLine, U32 firstIndex, U32 lastIndex, UWideString &text) const;
    void IncrementCaretPos(S32 count);
    void ProcessDownKey();
    void ProcessEndKey();
    void ProcessHomeKey();
    // true if a key of theirs is down; acts says that it's time to do it
    bool ProcessControlInput(bool acts);
    bool ProcessInput(bool acts);
    bool ProcessShiftInput(bool acts);
    void ProcessUpKey();
    void ScrollLeft();
    void ScrollRight(S32 count);
    void RemoveIMECompositionString();
    void SetIndexFromUpDownOffset();
    void SetupKeyboardForCapture();

    GERectangle mCopiedTextRectangle;               // a0
    GERhombus mSelectedBackground;                  // b0
    GERectangle mTextRectangle;                     // c8  within the border
    GEColor mSelectedBgColor;                       // d8
    GEColor mCursorColor;                           // e4
    GEColor mIMETextColor;                          // f0
    GEColor mCopiedIMETextColor;                    // fc
    UIScrollBar *mScrollBar;                        // 108 with several lines, or 0
    GELine *mCursor;                                // 10c
    GEText *mText;                                  // 110 for its font, and to measure
    GEText *mCopiedText;                            // 114
    TMPoll *mRepeatTimer;                           // 118 of 50 ms, for keys that are held
    TMPoll *mDelayTimer;                            // 11c of 0.5 s, before it repeats
    TMPoll *mCursorTimer;                           // 120 of 0.5 s, for its blinking
    TMPoll *mScrollTimer;                           // 124 of 25 ms, with the mouse held outside
    std::vector<UWideString> mLines;                // 128 at least one
    std::vector<UWideString> mCopiedLines;          // 138 those that are shown
    UWideString mPendingText;                       // 148 AddChar's: what comes after the line it's at
    UString mIMEAttributes;                         // 15c one for each byte of the composition
    UString mCopiedIMEAttributes;                   // 16c
    float mUpDownOffset;                            // 17c where the caret wants to be in another line
    float mUntabbedBgOpacity;                       // 180 while it doesn't have the focus
    U32 mSelectionLine;                             // 184 the end of the selection that isn't the caret
    U32 mCopiedFirstSelectedLine;                   // 188 from the first that is shown
    U32 mCopiedLastSelectedLine;                    // 18c
    U32 mMaxCharacters;                             // 190
    U32 mCharScroll;                                // 194
    U32 mCaretLine;                                 // 198
    U32 mNumberLinesDisplayed;                      // 19c
    U32 mIMELength;                                 // 1a0 of the composition
    U32 mIMEIndex;                                  // 1a4 where it is
    U32 mIMELine;                                   // 1a8
    U32 mCopiedFirstIMEIndex;                       // 1ac
    U32 mCopiedFirstIMELine;                        // 1b0
    U32 mCopiedLastIMEIndex;                        // 1b4
    U32 mCopiedLastIMELine;                         // 1b8
    S32 mCopiedLastSelectedIndex;                   // 1bc
    S32 mCopiedFirstSelectedIndex;                  // 1c0
    S32 mSelectionIndex;                            // 1c4
    S32 mCaretIndex;                                // 1c8
    S32 mStartingDisplayIndex;                      // 1cc
    bool mIsTextSelected;                           // 1d0
    bool mIsKeyHeld;                                // 1d1
    bool mCursorOn;                                 // 1d2
    bool mIsSelecting;                              // 1d3 with the mouse
    bool mCopiedCursorOn;                           // 1d4
    bool mCopiedIsTextSelected;                     // 1d5
    bool mIsNumeric;                                // 1d6
    bool mIsSingleLine;                             // 1d7
    bool mScrollBarCaptured;                        // 1d8
    bool mHasScrollBar;                             // 1d9
    bool mIsPasswordBox;                            // 1da
    bool mIsIMEOpen;                                // 1db
    bool mCopiedHasIMEText;                         // 1dc
    bool mWasAlwaysDirty;                           // 1dd before it got the keyboard
};

ASSERT_SIZE(UIEditBox, 0x1e0);

#endif
