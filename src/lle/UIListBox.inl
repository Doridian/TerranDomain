// UIListBox's members, for whoever makes an instance of it: lle has the one for
// UWideString (UIListBox.cpp), ee its own. UIListBox.h includes it where
// UILISTBOX_BODIES is defined.
#include "ErrorSystem.h"
#include "GELine.h"
#include "GERasterizer.h"
#include "TMTimer.h"
#include "UIForm.h"
#ifdef PORT
#include "../common/Look.h"
#endif

#ifdef PORT
#define kListScrollBarWidth ((int)LookGetTextSize(20))
#else
enum {
    kListScrollBarWidth = 20                        // our name
};
#endif

template <class T>
UIListBox<T>::UIListBox(U32 id, UNCHANGED std::vector<T> &lines, U32 lineHeight, bool autoSelect, const GERectangle &rectangle,
                        UIForm *form, U32 index, U32 borderThickness)
    : UIControl(kControlListBox, id, rectangle, form, index, borderThickness), mFocusedRectColor(1.0f, 1.0f, 0.0f),
      mCopiedFocusedRectColor(1.0f, 1.0f, 0.0f), mAutoSelect(autoSelect)
{
    mScrollBar = 0;
    mSelectedIndex = 0;
    mListDrawCount = 0;
    mLineHeight = lineHeight;
    mCopiedHasFocus = false;
    mCopiedHasSelection = false;
    mCopiedHasScrollBar = false;
    mIsLineHeld = false;
    mScrollBarCaptured = false;
    mDeletesScrollBar = false;
    mHasSelection = true;
    mBorderType = kBorderSunken;
    mRepeatTimer = new TMPoll(100, kTimeMilliseconds, false);
    mDelayTimer = new TMPoll(500, kTimeMilliseconds, false);
    mSelectedBackground = new GERhombus;
    mCopiedSelectedBackground = new GERhombus;
    mTextRectangle.SetLeft(mRectangle.GetLeft() + borderThickness);
    mTextRectangle.SetTop(mRectangle.GetTop() + borderThickness);
    mTextRectangle.SetBottom(mRectangle.GetBottom() - borderThickness);
    mTextRectangle.SetRight(mRectangle.GetRight() - borderThickness);
    mNumberLinesDisplayed = UMFloor(rectangle.GetHeight() - borderThickness * 2) / mLineHeight;
    if (mNumberLinesDisplayed > rectangle.GetHeight())
        mNumberLinesDisplayed = 1;
    mCopiedLines.resize(mNumberLinesDisplayed);
    mLines = lines;
    mScrollBarBgColor = GEColor(0.0f, 0.0f, 0.0f);
    mScrollBarBgOpacity = 0.0f;
    CheckScrollBar();
}

template <class T>
UIListBox<T>::~UIListBox()
{
    DeleteAllEntries();
    delete mScrollBar;
    delete mRepeatTimer;
    delete mDelayTimer;
    delete mSelectedBackground;
    delete mCopiedSelectedBackground;
}

template <class T>
void UIListBox<T>::AppendLine(const T &line)
{
    mLines.push_back(line);
    SetDirty(true);
    CheckScrollBar();
}

template <class T>
void UIListBox<T>::AppendStringArray(std::vector<T> &lines)
{
    for (U32 i = 0; i < lines.size(); i++)
        mLines.push_back(lines[i]);
    CheckScrollBar();
    SetDirty(true);
}

template <class T>
void UIListBox<T>::ChangeSelectionIndex(U32 index, bool shouldTrigger, bool shouldScroll)
{
    U32 lineCount = GetNumLines();
    if (lineCount > 0 && index >= GetNumLines())
        index = lineCount - 1;
    if (!mHasSelection || mSelectedIndex != index) {
        mSelectedIndex = index;
        SetDirty(true);
        if (shouldTrigger)
            FireTriggerEvent(kTriggerSelectionChanged);
        mHasSelection = true;
    }
    if (shouldScroll && mScrollBar != 0) {
        U32 start;
        CheckScrollBar();
        start = mScrollBar->GetSlider()->GetCurrentRangeValue();
        if (mSelectedIndex < start)
            mScrollBar->SetCurrentRangeValue(mSelectedIndex);
        else if (mSelectedIndex >= start + mNumberLinesDisplayed)
            mScrollBar->SetCurrentRangeValue(mSelectedIndex - mNumberLinesDisplayed + 1);
    }
}

template <class T>
void UIListBox<T>::ChangeWidth(U32 width)
{
    GERectangle rectangle;
    rectangle = mRectangle;
    rectangle.SetRight(rectangle.GetLeft() + width - 1.0f);
    UIControl::SetRectangle(rectangle);
}

template <class T>
void UIListBox<T>::ClearSelection()
{
    mHasSelection = false;
}

template <class T>
S32 UIListBox<T>::CopyData()
{
    GERectangle rectangle;
    S32 start;
    U32 i;
    U32 end;
    U32 copied = 0;

    S32 result = UIControl::CopyData();
    mCopiedHasFocus = false;
    mCopiedHasSelection = false;
    mCopiedTextRectangle.Copy(mTextRectangle);
    if (mDeletesScrollBar) {
        delete mScrollBar;
        mScrollBar = 0;
        mDeletesScrollBar = false;
    }
    if (mScrollBar != 0) {
        i = mScrollBar->GetSlider()->GetCurrentRangeValue();
        end = i + mNumberLinesDisplayed;
        mListDrawCount = mNumberLinesDisplayed;
        result = mScrollBar->CopyData();
        mCopiedHasScrollBar = true;
    } else {
        i = 0;
        end = GetNumLines();
        mListDrawCount = GetNumLines();
        mCopiedHasScrollBar = false;
    }
    if (mNumberLinesDisplayed > mCopiedLines.size())
        mCopiedLines.resize(mNumberLinesDisplayed);
    for (start = i; i < end; i++, copied++)
        mCopiedLines[copied] = mLines[i];
    if (GetNumLines() > 0 && mHasSelection && mSelectedIndex >= start && mSelectedIndex < end) {
        mCopiedHasSelection = true;
        rectangle = mCopiedTextRectangle;
        rectangle.SetTop((mCopiedTextRectangle.GetTop()) + (mSelectedIndex - start) * mLineHeight);
        rectangle.SetBottom(rectangle.GetTop() + mLineHeight - 1.0f);
        mSelectedBackground->SetRectangle(rectangle);
        *mCopiedSelectedBackground = *mSelectedBackground;
        if (mForm->GetTabbingOn() && mForm->GetTabStop() == mIndex) {
            mCopiedHasFocus = true;
            mCopiedFocusedRectColor = mFocusedRectColor;
        }
    }
    return result;
}

template <class T>
void UIListBox<T>::DeleteAllEntries()
{
    mLines.clear();
    mSelectedIndex = 0;
    ClearSelection();
    SetDirty(true);
    CheckScrollBar();
}

template <class T>
void UIListBox<T>::DeleteLine(U32 index)
{
    mLines.erase(mLines.begin() + index);
    SetDirty(true);
    if (mHasSelection && (mSelectedIndex > index || (GetNumLines() > 0 && mSelectedIndex == GetNumLines())))
        mSelectedIndex--;
    CheckScrollBar();
}

template <class T>
S32 UIListBox<T>::DrawPolygons()
{
    GELine line(GE2DPoint(), GE2DPoint(), mCopiedFocusedRectColor, mCopiedFocusedRectColor,
                1.0f);
    S32 result;
    U32 screen;

    result = UIControl::DrawPolygons();
    if (mCopiedHasScrollBar)
        result = mScrollBar->DrawPolygons();
    if (mCopiedHasSelection) {
        result = GetRasterizer()->Draw(mCopiedSelectedBackground, GetScreenIndex());
        if (mCopiedHasFocus) {
            GERectangle rectangle;
            rectangle = mCopiedSelectedBackground->GetRectangle();
            line.SetStartPoint(rectangle.GetTopLeft());
            line.SetEndPoint(rectangle.GetTopRight());
            screen = GetScreenIndex();
            result = GetRasterizer()->Draw(&line, 1, screen);
            line.SetEndPoint(rectangle.GetBottomLeft());
            screen = GetScreenIndex();
            result = GetRasterizer()->Draw(&line, 1, screen);
            line.SetStartPoint(rectangle.GetBottomRight());
            screen = GetScreenIndex();
            result = GetRasterizer()->Draw(&line, 1, screen);
            line.SetEndPoint(rectangle.GetTopRight());
            screen = GetScreenIndex();
            result = GetRasterizer()->Draw(&line, 1, screen);
        }
    }
    return result;
}

template <class T>
S32 UIListBox<T>::DrawText()
{
    DrawScrollBarText();
    mDrawCount--;
    return keseOK;
}

template <class T>
bool UIListBox<T>::FindString(const T &line, U32 &index) const
{
    bool found = false;
    for (U32 i = 0; i < GetNumLines(); i++) {
        if (mLines[i] == line) {
            found = true;
            index = i;
            break;
        }
    }
    return found;
}

template <class T>
S32 UIListBox<T>::GetCurrentSelection(U32 &index) const
{
    index = mSelectedIndex;
    if (mLines.size() > 0 && mHasSelection)
        return keseOK;
    return 13;
}

template <class T>
U32 UIListBox<T>::GetDisplayLine() const
{
    return mScrollBar != 0 ? mScrollBar->GetSlider()->GetCurrentRangeValue() : 0;
}

template <class T>
U32 UIListBox<T>::GetNumLines() const
{
    return mLines.size();
}

template <class T>
S32 UIListBox<T>::MouseWheelTurned(S32 delta)
{
    if (mScrollBar != 0) {
        mScrollBar->IncrementBy(delta);
        return keseOK;
    }
    return 9;
}

template <class T>
void UIListBox<T>::ReplaceLine(const T &line, U32 index)
{
    mLines[index] = line;
    SetDirty(true);
}

template <class T>
void UIListBox<T>::SetLocation(const GE2DPoint &location)
{
    GE2DPoint topRight;
    UIControl::SetLocation(location);
    mTextRectangle.SetLeft(mRectangle.GetLeft() + GetBorderThickness());
    mTextRectangle.SetTop(mRectangle.GetTop() + GetBorderThickness());
    mTextRectangle.SetBottom(mRectangle.GetBottom() - GetBorderThickness());
    mTextRectangle.SetRight(mRectangle.GetRight() - GetBorderThickness());
    if (mScrollBar != 0 && !mDeletesScrollBar) {
        mTextRectangle.SetRight(mRectangle.GetRight() - kListScrollBarWidth);
        topRight = mTextRectangle.GetTopRight();
        topRight.SetX(topRight.GetX() + 1.0f);
        mScrollBar->SetRectangle(
            GERectangle(topRight, GE2DPoint(mRectangle.GetRight(), mTextRectangle.GetBottom())));
    }
    mNumberLinesDisplayed = UMFloor(mRectangle.GetHeight() - GetBorderThickness() * 2) / mLineHeight;
    SetBgRectangle(mTextRectangle);
    CheckScrollBar();
}

#ifdef PORT
template <class T>
void UIListBox<T>::FollowSize(U32 lineHeight)
{
    // another scroll bar is made, as its arrows have the old size
    delete mScrollBar;
    mScrollBar = 0;
    mCopiedHasScrollBar = false;
    mDeletesScrollBar = false;
    mScrollBarCaptured = false;
    mListDrawCount = 0;
    mLineHeight = lineHeight;
    SetLocation(mRectangle.GetTopLeft());
    if (mNumberLinesDisplayed == 0)
        mNumberLinesDisplayed = 1;
    mCopiedLines.resize(mNumberLinesDisplayed);
    SetDirty(true);
}
#endif

template <class T>
void UIListBox<T>::SetScrollBarBgOpacity(float opacity)
{
    if (mScrollBar != 0)
        mScrollBar->SetBgOpacity(opacity);
    mScrollBarBgOpacity = opacity;
}

template <class T>
void UIListBox<T>::SetScrollBarBgColor(const GEColor &color)
{
    if (mScrollBar != 0)
        mScrollBar->SetBgColor(color);
    mScrollBarBgColor = color;
}

template <class T>
void UIListBox<T>::Sort()
{
    std::sort(mLines.begin(), mLines.end(), UWSNoCaseAlphaSort());
}

template <class T>
S32 UIListBox<T>::UpdateKeyboard()
{
    bool isPressed = false;
    bool shouldMove = false;

    if (mDelayTimer->GetIsRunning()) {
        if (mDelayTimer->Poll() != 0) {
            mDelayTimer->Stop();
            shouldMove = true;
            mRepeatTimer->Start();
        }
    } else if (mRepeatTimer->GetIsRunning()) {
        if (mRepeatTimer->Poll() != 0)
            shouldMove = true;
    } else {
        mDelayTimer->Start();
        shouldMove = true;
    }
    if (DownKeyPressed()) {
        isPressed = true;
        if (shouldMove)
            ProcessDown();
    }
    if (UpKeyPressed()) {
        isPressed = true;
        if (shouldMove)
            ProcessUp();
    }
    if (HomeKeyPressed()) {
        isPressed = true;
        ProcessHome();
    }
    if (EndKeyPressed()) {
        isPressed = true;
        ProcessEnd();
    }
    if (EnterKeyPressed()) {
        isPressed = true;
        FireTriggerEvent(kTriggerEnter);
    }
    if (!isPressed) {
        mDelayTimer->Stop();
        mRepeatTimer->Stop();
    }
    return keseOK;
}

template <class T>
void UIListBox<T>::ButtonDown()
{
    if (!mIsLineHeld && !mAutoSelect) {
        S32 start = mScrollBar != 0 ? mScrollBar->GetSlider()->GetCurrentRangeValue() : 0;
        float y = GetMouseLocation().GetY();
        S32 index = UMFloor((y - mTextRectangle.GetTop()) / mLineHeight + start);
        if (index < GetNumLines())
            ChangeSelectionIndex(index, true, false);
#ifdef PORT
        if (index < (S32)GetNumLines())         // not a click below the last line
#endif
        FireTriggerEvent(kTriggerLineDown);
        mIsLineHeld = true;
    }
}

template <class T>
void UIListBox<T>::ButtonUp()
{
    FireTriggerEvent(kTriggerLineUp);
}

template <class T>
S32 UIListBox<T>::DrawScrollBarText()
{
    return mCopiedHasScrollBar ? mScrollBar->DrawText() : keseOK;
}

template <class T>
S32 UIListBox<T>::MouseLButtonDown()
{
    S32 result = keseOK;

    if (mForm->GetTabStop() != mIndex && GetTabable())
        mForm->SetTabStop(mIndex);
    if (mScrollBar != 0 && mScrollBar->GetRectangle().Contains(GetMouseLocation())) {
        result = mScrollBar->MouseLButtonDown();
        CaptureMouse();
        mScrollBarCaptured = true;
    } else if (mTextRectangle.Contains(GetMouseLocation())) {
        ButtonDown();
        CaptureMouse();
    }
    return result;
}

template <class T>
S32 UIListBox<T>::MouseLButtonUp()
{
    S32 result = keseOK;
    GERectangle rectangle;

    if (mScrollBarCaptured)
        result = mScrollBar->MouseLButtonUp();
    else if (mTextRectangle.Contains(GetMouseLocation())) {
        rectangle = mTextRectangle;
        U32 start = mScrollBar != 0 ? mScrollBar->GetSlider()->GetCurrentRangeValue() : 0;
        float lineHeight = mLineHeight;
        rectangle.SetTop(rectangle.GetTop() + (mSelectedIndex - start) * lineHeight);
        rectangle.SetBottom(rectangle.GetTop() + lineHeight);
        if (rectangle.Contains(GetMouseLocation()))
            ButtonUp();
    }
    ReleaseCapturedMouse();
    mScrollBarCaptured = false;
    mIsLineHeld = false;
    return result;
}

template <class T>
S32 UIListBox<T>::MouseLButtonDoublePressed()
{
    S32 result = keseOK;

    if (mTextRectangle.Contains(GetMouseLocation())) {
        S32 start = mScrollBar != 0 ? mScrollBar->GetSlider()->GetCurrentRangeValue() : 0;
        float y = GetMouseLocation().GetY();
        S32 index = UMFloor((y - mTextRectangle.GetTop()) / mLineHeight + start);
        if (index < GetNumLines())
            ChangeSelectionIndex(index, true, false);
#ifdef PORT
        if (index < (S32)GetNumLines())         // not a click below the last line
#endif
        FireTriggerEvent(kTriggerDoublePressed);
    } else {
        mIsLeftMouseButtonDown = true;
        result = MouseLButtonDown();
    }
    return result;
}

template <class T>
S32 UIListBox<T>::MouseMove(const GE2DPoint &location)
{
    S32 result = keseOK;

    if (mScrollBarCaptured)
        result = mScrollBar->MouseMove(location);
    else if (mAutoSelect && mTextRectangle.Contains(location)) {
        S32 start = mScrollBar != 0 ? mScrollBar->GetSlider()->GetCurrentRangeValue() : 0;
        float y = GetMouseLocation().GetY();
        S32 index = UMFloor(y - mTextRectangle.GetTop()) / mLineHeight + start;
        S32 end = start + mNumberLinesDisplayed;
        if (index >= end)
            index = end - 1;
        if (index < (S32)GetNumLines())
            ChangeSelectionIndex(index, true, false);
    }
    return result;
}

template <class T>
S32 UIListBox<T>::MouseRButtonDown()
{
    return keseOK;
}

template <class T>
S32 UIListBox<T>::MouseRButtonUp()
{
    return keseOK;
}

template <class T>
void UIListBox<T>::ProcessDown()
{
    if (mSelectedIndex + 1 < GetNumLines()) {
        ChangeSelectionIndex(mSelectedIndex + 1, true, false);
        if (mScrollBar != 0) {
            S32 start = mScrollBar->GetSlider()->GetCurrentRangeValue();
            if ((S32)mSelectedIndex < start)
                mScrollBar->SetCurrentRangeValue(mSelectedIndex);
            else if (mSelectedIndex >= start + mNumberLinesDisplayed)
                mScrollBar->SetCurrentRangeValue(mSelectedIndex - mNumberLinesDisplayed + 1);
        }
        SetDirty(true);
    }
}

template <class T>
void UIListBox<T>::ProcessEnd()
{
    if (mSelectedIndex < GetNumLines()) {
        if (mScrollBar != 0)
            mScrollBar->SetCurrentRangeValue(mScrollBar->GetSlider()->GetMaxRange());
        ChangeSelectionIndex(GetNumLines() - 1, true, false);
        SetDirty(true);
    }
}

template <class T>
void UIListBox<T>::ProcessHome()
{
    if (mSelectedIndex > 0) {
        if (mScrollBar != 0)
            mScrollBar->SetCurrentRangeValue(0);
        ChangeSelectionIndex(0, true, false);
        SetDirty(true);
    }
}

template <class T>
void UIListBox<T>::ProcessUp()
{
    if (mSelectedIndex != 0) {
        ChangeSelectionIndex(mSelectedIndex - 1, true, false);
        if (mScrollBar != 0) {
            U32 start = mScrollBar->GetSlider()->GetCurrentRangeValue();
            if (mSelectedIndex < start)
                mScrollBar->SetCurrentRangeValue(mSelectedIndex);
            else if (mSelectedIndex >= start + mNumberLinesDisplayed)
                mScrollBar->SetCurrentRangeValue(mSelectedIndex - mNumberLinesDisplayed + 1);
        }
        SetDirty(true);
    }
}

template <class T>
void UIListBox<T>::TabbedTo()
{
    SetDirty(true);
}

template <class T>
void UIListBox<T>::TabbedFrom()
{
    ReleaseCapturedMouse();
    ReleaseCapturedKeyboard();
    mIsLineHeld = false;
    mScrollBarCaptured = false;
    SetDirty(true);
}

template <class T>
void UIListBox<T>::CheckScrollBar()
{
    if (mScrollBar != 0 && !mDeletesScrollBar) {
        if (GetNumLines() <= mNumberLinesDisplayed) {
            mDeletesScrollBar = true;
            SetDirty(true);
            mTextRectangle.SetRight(mRectangle.GetRight() - mBorderThickness);
            SetBgRectangle(mTextRectangle);
        } else
            mScrollBar->SetRange(0, GetNumLines() - mNumberLinesDisplayed);
    } else if (GetNumLines() > mNumberLinesDisplayed) {
        if (mScrollBar == 0) {
            mScrollBar = new UIScrollBar(
                GetId(), GE2DPoint(mRectangle.GetRight() - kListScrollBarWidth + 1.0f, mTextRectangle.GetTop()),
                mTextRectangle.GetHeight() + 1.0f, kSliderVertical, GetForm(), GetIndex(),
                GetBorderThickness());
            mScrollBar->SetPageSize(mNumberLinesDisplayed > 1 ? mNumberLinesDisplayed - 1 : mNumberLinesDisplayed);
            mScrollBar->SetCurrentRangeValue(mSelectedIndex);
            mScrollBar->SetBgColor(mScrollBarBgColor);
            mScrollBar->SetBgOpacity(mScrollBarBgOpacity);
        }
        mTextRectangle.SetRight(mRectangle.GetRight() - kListScrollBarWidth);
        mScrollBar->SetRange(0, GetNumLines() - mNumberLinesDisplayed);
        SetBgRectangle(mTextRectangle);
        mDeletesScrollBar = false;
    }
}
