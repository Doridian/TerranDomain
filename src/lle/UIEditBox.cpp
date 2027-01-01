#include "UIEditBox.h"

#include "ErrorSystem.h"
#include "GELine.h"
#include "GERasterizer.h"
#include "GEWindow.h"
#include "ISKeyboard.h"
#include "InputSystem.h"
#include "TMTimer.h"
#include "UIForm.h"
#include "UIManager.h"
#include "../common/Spend.h"

#include <imm.h>
#include <mbctype.h>
#include <windows.h>
#ifdef PORT
#include "../common/Look.h"
#endif

// of a scroll bar, in pixels (our name)
#ifdef PORT
#define kScrollBarWidth ((int)LookGetTextSize(20))
#else
static const float kScrollBarWidth = 20.0f;
#endif

UIEditBox::UIEditBox(U32 id, GEFont *font, U32 maxCharacters, bool isNumeric, const GERectangle &rectangle,
                     UIForm *form, U32 index, U32 borderThickness, bool isMultiLine, bool isPasswordBox)
    : UIControl(kControlEditBox, id, rectangle, form, index, borderThickness)
{
    mCaretIndex = 0;
    mIsTextSelected = false;
    mCharScroll = 1;
    mStartingDisplayIndex = 0;
    mCaretLine = 0;
    mMaxCharacters = maxCharacters;
    mCursorOn = false;
    mIsKeyHeld = false;
    mIsSelecting = false;
    mIsSingleLine = !isMultiLine;
    mScrollBarCaptured = false;
    if (!isMultiLine)
        mIsPasswordBox = isPasswordBox;
    else
        mIsPasswordBox = false;
    mIsNumeric = isNumeric;
    mUntabbedBgOpacity = 0.0f;
    mSelectionLine = 0;
    mCopiedFirstSelectedLine = 0;
    mCopiedLastSelectedLine = 0;
    mCopiedLastSelectedIndex = 0;
    mCopiedFirstSelectedIndex = 0;
    mSelectionIndex = 0;
    mIMEIndex = 0;
    mIMELine = 0;
    mIMELength = 0;
    mCopiedCursorOn = false;
    mCopiedIsTextSelected = false;
    mHasScrollBar = false;
    mIsIMEOpen = false;
    mCopiedFirstIMEIndex = 0;
    mCopiedFirstIMELine = 0;
    mCopiedHasIMEText = false;
    mCopiedLastIMEIndex = 0;
    mCopiedLastIMELine = 0;
    mWasAlwaysDirty = false;
    mIMETextColor = GEColor(0.0f, 1.0f, 0.0f);
    mCopiedIMETextColor = mIMETextColor;
    mUpDownOffset = 0.0f;
    mBorderType = kBorderSunken;
    mCursor = new GELine(GE2DPoint(), GE2DPoint(), GEColor(0.0f, 0.0f, 0.0f), GEColor(0.0f, 0.0f, 0.0f), 1.0f);
    mLines.resize(1);
    mLines[mCaretLine] = "";
    mPendingText = "";
    mRepeatTimer = new TMPoll(50, kTimeMilliseconds, false);
    mDelayTimer = new TMPoll(500, kTimeMilliseconds, false);
    mCursorTimer = new TMPoll(500, kTimeMilliseconds, false);
    mScrollTimer = new TMPoll(25, kTimeMilliseconds, false);
    mText = new GEText(font);
    mCopiedText = new GEText(font);
    mText->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
    mText->SetBgColor(GEColor(0.0f, 0.0f, 0.0f));
    mText->SetIsTransparent(true);

    mTextRectangle.SetTop(mRectangle.GetTop() + borderThickness);
    mTextRectangle.SetLeft(mRectangle.GetLeft() + borderThickness);
    mTextRectangle.SetRight(mRectangle.GetRight() - borderThickness);
    mTextRectangle.SetBottom(mRectangle.GetBottom() - borderThickness);
    if (mTextRectangle.GetTop() > mTextRectangle.GetBottom()) {
        mTextRectangle.SetTop(mRectangle.GetHeight() * 0.5f + mRectangle.GetTop());
        mTextRectangle.SetBottom(mTextRectangle.GetTop() + 1.0f);
    }
    if (mTextRectangle.GetLeft() > mTextRectangle.GetRight()) {
        mTextRectangle.SetLeft(mRectangle.GetWidth() * 0.5f + mRectangle.GetLeft());
        mTextRectangle.SetRight(mTextRectangle.GetLeft() + 1.0f);
    }
    mNumberLinesDisplayed = UMFloor(mTextRectangle.GetHeight() / font->GetHeight());
    if (!mIsSingleLine) {
        mHasScrollBar = true;
        mTextRectangle.SetRight(mRectangle.GetRight() - kScrollBarWidth);
        mScrollBar = new UIScrollBar(GetId(), mTextRectangle.GetTopRight(), mTextRectangle.GetHeight(), kSliderVertical,
                                     GetForm(), GetIndex(), GetBorderThickness());
        mScrollBar->SetRange(0, 0);
        mScrollBar->SetPageSize(mNumberLinesDisplayed > 0 ? mNumberLinesDisplayed - 1 : 0);
        mCopiedLines.resize(mNumberLinesDisplayed);
    } else {
        mCopiedLines.resize(1);
        mScrollBar = 0;
    }
}

UIEditBox::~UIEditBox()
{
    delete mRepeatTimer;
    delete mDelayTimer;
    delete mCursorTimer;
    delete mCursor;
    delete mText;
    delete mCopiedText;
    delete mScrollBar;
    delete mScrollTimer;
}

const char *UIEditBox::AddChar(const char *text)
{
    UWideString line;
    UWideString character;
    UWideString empty;
    U32 count = _tcsclen(text);
    U32 tabCount = 0;
    bool isNewLine = false;
    U32 at;

    if (mIsTextSelected)
        DeleteSelectedText();
    line = mLines[mCaretLine];
    at = _tcsclen(line);
    mPendingText = "";
    if (count != 0) {
        if (mIsSingleLine) {
            char *rest;
            while (at < mMaxCharacters && *text != '\0') {
                if (!mIsNumeric || _istdigit(_tcsnextc(text))) {
                    character.CopyString(text, 1);
                    mPendingText += character;
#ifdef PORT
                    at++;               // what is refused doesn't count
#endif
                }
#ifndef PORT
                at++;
#endif
                text = _tcsinc(text);
            }
            _tcsclen(mPendingText);
            rest = _tcsninc(line, mCaretIndex);
            mPendingText += rest;
            _tcscpy(rest, "");
            line += mPendingText;
            mLines[mCaretLine] = line;
        } else {
            const char *rest;
            const char *pending;
            at = mCaretLine;
            mPendingText.CopyString(line, mCaretIndex);
            rest = _tcsninc(line, mCaretIndex);
            mPendingText += text;
            mPendingText += rest;
            pending = mPendingText;
            while (_tcscmp(pending, "") != 0) {
                const char *start;
                float width;
                U32 wordEnd;                        // after the last space
                line = "";
                width = 0.0f;
                wordEnd = 0;
                count = 0;
                start = pending;
                for (;;) {
                    if (tabCount == 0) {
                        character.CopyString(pending, 1);
                        if (_tcsncmp(pending, "\n", 1) == 0) {
                            isNewLine = true;
                            pending = _tcsinc(pending);
                            line += "\n";
                        } else if (_istspace(_tcsnextc(pending))) {
                            wordEnd = count + 1;
                        } else if (_tcsncmp(pending, "\r", 1) == 0) {
                            character = "";
                        } else if (_tcsncmp(pending, "\t", 1) == 0) {
                            tabCount = 4;
                            character = "";
                        }
                    } else {
                        character = " ";
                        tabCount--;
                    }
                    mText->SetText(character);
                    width += mText->GetTextExtent().GetWidth();
                    if (width <= mTextRectangle.GetWidth() && !isNewLine) {
                        line += character;
                        if (tabCount == 0)
                            pending = _tcsinc(pending);
                        count++;
                        if (_tcscmp(pending, "") == 0 || pending == start) {
                            mLines[at] = line;
                            break;
                        }
                    } else {
                        if (wordEnd > 0 && !isNewLine && wordEnd < count + 1) {
                            pending = _tcsninc(mPendingText, wordEnd);
                            mLines[at].CopyString(line, wordEnd);
                            if (at == mCaretLine && mCaretIndex > (S32)mLines[at].GetLength()) {
                                mCaretIndex -= wordEnd;
                                mCaretLine++;
                            }
                        } else {
                            mLines[at] = line;
                        }
                        if (at == mLines.size() - 1)
                            mLines.push_back(empty);
                        isNewLine = false;
                        at++;
                        character = pending;
                        character += mLines[at];
                        mPendingText = character;
                        pending = mPendingText;
                        break;
                    }
                }
            }
        }
    }
    return text;
}

void UIEditBox::AddIMEResultString(const UWideString &text)
{
    bool wasOpen = mIsIMEOpen;
    const char *character = text;

    RemoveIMECompositionString();
    mIsIMEOpen = false;
    while (*character != '\0') {
        mForm->GetManager()->UpdateTranslatedKey(character, 1);
        character = _tcsinc(character);
    }
    mIMEIndex = mCaretIndex;
    mIMELine = mCaretLine;
    mIsIMEOpen = wasOpen;
}

void UIEditBox::BackSpaceChar()
{
    if (!mIsSingleLine && mCaretLine != 0) {
        if (mCaretIndex == 0) {
            DecrementCaretPos();
            DeleteChar();
            ComputeCaretLocation(true);
        } else {
            DecrementCaretPos();
            DeleteChar();
        }
    } else if (mCaretIndex > 0) {
        DecrementCaretPos();
        DeleteChar();
    }
}

void UIEditBox::CalculateCaretFromMouseLocation(U32 &line, S32 &index, const GE2DPoint &location) const
{
    UWideString character;
    S32 x = UMFloor(mTextRectangle.GetLeft());
    S32 i = mStartingDisplayIndex;

    if (mIsSingleLine) {
        line = 0;
    } else {
        if (location.GetY() < mTextRectangle.GetTop())
            line = mScrollBar->GetSlider()->GetCurrentRangeValue();
        else if (location.GetY() > mTextRectangle.GetBottom())
            line = mScrollBar->GetSlider()->GetCurrentRangeValue() + mNumberLinesDisplayed - 1;
        else
            line = mScrollBar->GetSlider()->GetCurrentRangeValue()
                 + UMFloor((location.GetY() - mTextRectangle.GetTop()) / mText->GetFont()->GetHeight());
        if (line >= mLines.size())
            line = mLines.size() - 1;
    }
    if (location.GetX() > mTextRectangle.GetLeft()) {
        const char *text = _tcsninc(mLines[line], mStartingDisplayIndex);
        S32 length;
        if (!mIsSingleLine && _tcschr(text, '\n') != 0)
            length = mLines[line].GetLength() - 1;
        else
            length = mLines[line].GetLength();
        while (++i <= length) {
            char *end;
            character.CopyString(text, 1);
            end = _tcsinc(character);
            _tcscpy(end, "");
            mText->SetText(character);
            x += UMFloor(mText->GetTextExtent().GetWidth());
            if (x > mTextRectangle.GetRight() || x > location.GetX())
                break;
            text = _tcsinc(text);
        }
        i--;
    }
    index = i;
}

S32 UIEditBox::ChangeIMECompositionString(const UWideString &text, const UString &attributes, U32 caret)
{
    if (mIsIMEOpen == true) {
        RemoveIMECompositionString();
        AddChar(text);
        mIMEAttributes = attributes;
        mIMEIndex = mCaretIndex;
        mIMELine = mCaretLine;
        mIMELength = text.GetLength();
        IncrementCaretPos(_tcsnccnt(text, caret));
    }
    return keseOK;
}

void UIEditBox::ChangeFont(GEFont *font)
{
    if (mText != 0) {
        mText->SetFont(font);
        mCopiedText->SetFont(font);
    }
}

void UIEditBox::ChangeWidth(U32 width)
{
    GERectangle rectangle;
    rectangle = mRectangle;
    rectangle.SetRight(rectangle.GetLeft() + width - 1.0f);
    UIControl::SetRectangle(rectangle);
    mTextRectangle.SetTop(mRectangle.GetTop() + mBorderThickness);
    mTextRectangle.SetLeft(mRectangle.GetLeft() + mBorderThickness);
    mTextRectangle.SetBottom(mRectangle.GetBottom() - mBorderThickness);
    if (mHasScrollBar)
        mTextRectangle.SetRight(mRectangle.GetRight() - mBorderThickness - kScrollBarWidth);
    else
        mTextRectangle.SetRight(mRectangle.GetRight() - mBorderThickness);
}

void UIEditBox::CheckScrollBar()
{
    if (mScrollBar != 0) {
        if (mLines.size() <= mNumberLinesDisplayed) {
            if (mScrollBar->GetSlider()->GetMaxRange() > 0) {
                mScrollBar->SetRange(0, 0);
                ComputeCaretLocation(true);
            }
            if (mHasScrollBar == true) {
                mHasScrollBar = false;
                SetRectangle(GERectangle(mRectangle.GetTopLeft(), GE2DPoint(mRectangle.GetRight() - kScrollBarWidth,
                                                                            mRectangle.GetBottom())));
                mTextRectangle.SetRight(mRectangle.GetRight() - mBorderThickness);
            }
        } else {
            if (mScrollBar->GetSlider()->GetMaxRange() != mLines.size() - mNumberLinesDisplayed) {
                mScrollBar->SetRange(0, mLines.size() - mNumberLinesDisplayed);
                ComputeCaretLocation(true);
            }
            if (!mHasScrollBar) {
                mHasScrollBar = true;
                SetRectangle(GERectangle(mRectangle.GetLeft(), mRectangle.GetTop(),
                                         mRectangle.GetRight() + kScrollBarWidth, mRectangle.GetBottom()));
            }
        }
    }
}

S32 UIEditBox::CloseIMECompositionString()
{
    if (mIsIMEOpen == true) {
        RemoveIMECompositionString();
        mIsIMEOpen = false;
    }
    return keseOK;
}

void UIEditBox::ComputeCaretLocation(bool setsUpDownOffset)
{
    GE2DPoint location;

    GetLocationFromIndex(mCaretIndex, mCaretLine, location);
    if (setsUpDownOffset)
        mUpDownOffset = location.GetX() - mTextRectangle.GetLeft();
    if (mScrollBar != 0) {
        U32 first = mScrollBar->GetSlider()->GetCurrentRangeValue();
        if (mCaretLine < first)
            mScrollBar->SetCurrentRangeValue(mCaretLine);
        else if (mCaretLine >= first + mNumberLinesDisplayed)
            mScrollBar->SetCurrentRangeValue(mCaretLine - mNumberLinesDisplayed + 1);
    }
}

void UIEditBox::ComputeDrawingIndex()
{
    const char *text;

    mPendingText.CopyString(mLines[mCaretLine], mCaretIndex);
    _tcsninc(mPendingText, mCaretIndex);
    text = mPendingText;
    for (mStartingDisplayIndex = 0; mStartingDisplayIndex < mCaretIndex;) {
        mText->SetText(text);
        if (mText->GetTextExtent().GetWidth() < mTextRectangle.GetWidth())
            break;
        mStartingDisplayIndex++;
        text = _tcsinc(text);
    }
}

void UIEditBox::Copy()
{
    if (mIsTextSelected) {
        UWideString text("");
        HGLOBAL memory;

        GetSelectedText(text);
        memory = GlobalAlloc(GHND, text.GetAllocatedLength() + 1);
        char *data = (char *)GlobalLock(memory);
        _tcscpy(data, text);
        GlobalUnlock(memory);
        if (OpenClipboard(0)) {
            EmptyClipboard();
            SetClipboardData(CF_TEXT, memory);
            CloseClipboard();
        }
    }
}

S32 UIEditBox::CopyData()
{
    GE2DPoint caret;
    UWideString password;
    S32 result;
    U32 first;
    U32 end;

    CheckScrollBar();
    result = UIControl::CopyData();
    if (mCursorTimer->GetIsRunning() == true && mCursorTimer->Poll() > 0)
        mCursorOn = !mCursorOn;
    if (mCursorOn) {
        if (mScrollBar != 0) {
            U32 line = mScrollBar->GetSlider()->GetCurrentRangeValue();
            if (mCaretLine < line || mCaretLine >= line + mNumberLinesDisplayed)
                mCopiedCursorOn = false;
            else
                mCopiedCursorOn = true;
        } else {
            mCopiedCursorOn = true;
        }
        if (mCopiedCursorOn) {
            GetLocationFromIndex(mCaretIndex, mCaretLine, caret);
            mCursor->SetStartPoint(caret);
            mCursor->SetEndPoint(GE2DPoint(caret.GetX(), caret.GetY() + mText->GetFont()->GetHeight()));
            mCursor->SetColor(mCursorColor);
        }
    } else {
        mCopiedCursorOn = false;
    }

    if (mIsSingleLine) {
        const char *text;
        if (!mIsPasswordBox) {
            text = _tcsninc(mLines[mCaretLine], mStartingDisplayIndex);
        } else {
            password.Clear();
            for (U32 i = 0; i < mLines[mCaretLine].GetLength(); i++)
                password += UWideString("*");
            text = _tcsninc(password, mStartingDisplayIndex);
        }
        caret.SetXY(mTextRectangle.GetLeft(), mTextRectangle.GetTop());
        mText->SetLocation(caret);
        mText->SetText(text);
        mCopiedLines[0] = text;
        if (mIsIMEOpen == true) {
            mCopiedFirstIMEIndex = mIMEIndex;
            if (mCopiedFirstIMEIndex < mStartingDisplayIndex)
                mCopiedFirstIMEIndex = 0;
            else
                mCopiedFirstIMEIndex -= mStartingDisplayIndex;
            mCopiedLastIMEIndex = mIMELength + mCopiedFirstIMEIndex;
            mCopiedFirstIMELine = 0;
            mCopiedLastIMELine = 0;
            mCopiedHasIMEText = true;
            mCopiedIMETextColor = mIMETextColor;
            mCopiedIMEAttributes = mIMEAttributes;
        } else {
            mCopiedHasIMEText = false;
        }
        first = 0;
        end = 1;
    } else {
        first = mScrollBar->GetSlider()->GetCurrentRangeValue();
        end = first + mNumberLinesDisplayed;
        for (U32 i = first; i < end; i++) {
            if (i < mLines.size()) {
                if (_tcschr(mLines[i], '\n') != 0)
                    mCopiedLines[i - first].CopyString(mLines[i], mLines[i].GetLength() - 1);
                else
                    mCopiedLines[i - first] = mLines[i];
            } else {
                mCopiedLines[i - first] = "";
            }
        }
        result = mScrollBar->CopyData();
        if (mIsIMEOpen == true) {
            U32 length;
            mCopiedHasIMEText = true;
            mCopiedIMETextColor = mIMETextColor;
            mCopiedIMEAttributes = mIMEAttributes;
            mCopiedFirstIMEIndex = mIMEIndex;
            mCopiedFirstIMELine = mIMELine;
            if (mCopiedFirstIMELine < first) {
                mCopiedFirstIMELine = 0;
                mCopiedFirstIMEIndex = 0;
            } else if (mCopiedFirstIMELine >= end) {
                mCopiedHasIMEText = false;
            } else {
                mCopiedFirstIMELine -= first;
            }
            length = _tcsclen(_tcsninc(mLines[mIMELine], mIMEIndex));
            if ((S32)length < (S32)mIMELength) {
                S32 rest = mIMELength - length;
                U32 line = mIMELine + 1;
                while (rest > 0) {
                    rest -= mLines[line].GetLength();
                    line++;
                }
                mCopiedLastIMELine = line - first - 1;
                mCopiedLastIMEIndex = mLines[line - 1].GetLength() + rest;
            } else {
                mCopiedLastIMEIndex = mIMELength + mIMEIndex;
                mCopiedLastIMELine = mIMELine - first;
            }
        } else {
            mCopiedHasIMEText = false;
        }
    }

    mCopiedTextRectangle = mTextRectangle;
    *mCopiedText = *mText;
    if (mIsTextSelected) {
        mSelectedBackground.SetColor(mSelectedBgColor);
        mCopiedIsTextSelected = true;
        if (mCaretLine < mSelectionLine) {
            mCopiedFirstSelectedLine = mCaretLine;
            mCopiedLastSelectedLine = mSelectionLine;
            mCopiedLastSelectedIndex = mSelectionIndex;
            mCopiedFirstSelectedIndex = mCaretIndex;
        } else {
            mCopiedFirstSelectedLine = mSelectionLine;
            mCopiedLastSelectedLine = mCaretLine;
            mCopiedFirstSelectedIndex = mSelectionIndex;
            mCopiedLastSelectedIndex = mCaretIndex;
        }
        if (mCopiedFirstSelectedLine == mCopiedLastSelectedLine && mCaretIndex < mSelectionIndex) {
            mCopiedLastSelectedIndex = mSelectionIndex;
            mCopiedFirstSelectedIndex = mCaretIndex;
        }
        if (mCopiedFirstSelectedIndex <= mStartingDisplayIndex)
            mCopiedFirstSelectedIndex = 0;
        else
            mCopiedFirstSelectedIndex -= mStartingDisplayIndex;
        if (mCopiedLastSelectedIndex <= mStartingDisplayIndex)
            mCopiedLastSelectedIndex = 0;
        else
            mCopiedLastSelectedIndex -= mStartingDisplayIndex;
        if (mCopiedFirstSelectedLine < first) {
            mCopiedFirstSelectedLine = 0;
            mCopiedFirstSelectedIndex = 0;
        } else if (mCopiedFirstSelectedLine >= end) {
            mCopiedIsTextSelected = false;
        } else {
            mCopiedFirstSelectedLine -= first;
        }
        if (mCopiedLastSelectedLine >= end) {
            mCopiedLastSelectedLine = end - first - 1;
            mCopiedLastSelectedIndex = mCopiedLines[mCopiedLastSelectedLine].GetLength();
        } else if ((S32)(mCopiedLastSelectedLine - first) >= 0) {
            mCopiedLastSelectedLine -= first;
        } else {
            mCopiedIsTextSelected = false;
        }
    } else {
        mCopiedIsTextSelected = false;
    }
    return result;
}

void UIEditBox::Cut()
{
    if (mIsTextSelected) {
        Copy();
        DeleteSelectedText();
    }
}

void UIEditBox::DecrementCaretPos()
{
    mCaretIndex--;
    if (mCaretIndex >= 0) {
        if (mStartingDisplayIndex != 0 && mCaretIndex <= mStartingDisplayIndex)
            ScrollLeft();
        else
            ComputeCaretLocation(true);
        SetDirty(true);
    } else if (mCaretLine > 0) {
        mCaretLine--;
        mCaretIndex = mLines[mCaretLine].GetLength() - 1;
        ComputeCaretLocation(true);
        SetDirty(true);
    } else {
        mCaretIndex = 0;
    }
}

void UIEditBox::DeleteChar()
{
    S32 index = mCaretIndex;
    U32 line = mCaretLine;

    IncrementCaretPos(1);
    S32 lastIndex = mCaretIndex;
    U32 lastLine = mCaretLine;
    mCaretIndex = index;
    mCaretLine = line;
    DeleteText(index, line, lastIndex, lastLine);
}

void UIEditBox::DeleteLine(U32 line)
{
    std::vector<UWideString>::iterator at = mLines.begin() + line;

    SPEND(4, mLines.size());
    if (mCaretLine > line) {
        mCaretLine--;
    } else if (mCaretLine == line) {
        if (mCaretLine == mLines.size() - 1)
            mCaretLine--;
        mCaretIndex = mLines[mCaretLine].GetLength();
    }
    mLines.erase(at);
    if (mScrollBar != 0 && mLines.size() >= mNumberLinesDisplayed) {
        S32 first = mScrollBar->GetSlider()->GetCurrentRangeValue();
        if (first > 0) {
            mScrollBar->SetCurrentRangeValue(first - 1);
            ComputeCaretLocation(true);
            SetDirty(true);
        }
    }
}

void UIEditBox::DeleteSelectedText()
{
    if (mIsTextSelected && !mIsIMEOpen) {
        U32 firstLine;
        U32 firstIndex;
        U32 lastLine;
        U32 lastIndex;

        mIsTextSelected = false;
        mIsSelecting = false;
        if (mCaretLine == mSelectionLine) {
            firstLine = mCaretLine;
            lastLine = mCaretLine;
            if (mCaretIndex < mSelectionIndex) {
                firstIndex = mCaretIndex;
                lastIndex = mSelectionIndex;
            } else {
                firstIndex = mSelectionIndex;
                lastIndex = mCaretIndex;
            }
        } else if (mCaretLine < mSelectionLine) {
            lastLine = mSelectionLine;
            lastIndex = mSelectionIndex;
            firstLine = mCaretLine;
            firstIndex = mCaretIndex;
        } else {
            firstLine = mSelectionLine;
            lastIndex = mCaretIndex;
            lastLine = mCaretLine;
            firstIndex = mSelectionIndex;
        }
        DeleteText(firstIndex, firstLine, lastIndex, lastLine);
    }
}

void UIEditBox::DeleteText(U32 firstIndex, U32 firstLine, U32 lastIndex, U32 lastLine)
{
    UWideString text;

    if (firstLine == lastLine) {
        text.CopyString(mLines[firstLine], firstIndex);
        text += _tcsninc(mLines[firstLine], lastIndex);
        mLines[firstLine] = text;
    } else {
        text.CopyString(mLines[firstLine], firstIndex);
        mLines[firstLine] = text;
        if (lastIndex == mLines[lastLine].GetLength()) {
            DeleteLine(lastLine);
        } else {
            const char *rest = _tcsninc(mLines[lastLine], lastIndex);
            mLines[lastLine] = rest;
            if (mCaretIndex > (S32)mLines[lastLine].GetLength())
                mCaretIndex = mLines[lastLine].GetLength();
        }
    }
    if (lastLine > 0) {
        for (U32 i = firstLine + 1; i < lastLine; i++)
            DeleteLine(firstLine + 1);
    }

    // what follows may fit into the line now
    if (firstLine > 0 && _tcschr(mLines[firstLine - 1], '\n') == 0) {
        firstLine--;
        firstIndex += mLines[firstLine].GetLength();
    }
    U32 line = firstLine;
    while (line + 1 < mLines.size() && _tcschr(mLines[line], '\n') == 0) {
        mCaretLine = line;
        mCaretIndex = mLines[line].GetLength();
        text = mLines[line + 1];
        DeleteLine(line + 1);
        AddChar(text);
        line++;
        if (line >= mLines.size() || text == mLines[line])
            break;
    }
    mCaretIndex = 0;
    mStartingDisplayIndex = 0;
    mCaretLine = firstLine;
    IncrementCaretPos(firstIndex);
    SetDirty(true);
    ComputeCaretLocation(true);
}

void UIEditBox::DeleteText()
{
    UWideString empty;

    mIsTextSelected = false;
    mCaretIndex = 0;
    mStartingDisplayIndex = 0;
    mCaretLine = 0;
    mLines.erase(mLines.begin() + 1, mLines.end());
    mLines[mCaretLine] = empty;
    SetDirty(true);
}

S32 UIEditBox::DrawPolygons()
{
    UWideString text;
    GELine underline;
    GERectangle rectangle;
    GE2DPoint start;
    S32 result = UIControl::DrawPolygons();

    if (mHasScrollBar)
        result = mScrollBar->DrawPolygons();
    if (mCopiedIsTextSelected) {
        for (U32 i = mCopiedFirstSelectedLine; i <= mCopiedLastSelectedLine; i++) {
            if (i == mCopiedFirstSelectedLine) {
                if (i == mCopiedLastSelectedLine)
                    GetSelectedTextRectangle(i, mCopiedFirstSelectedIndex, mCopiedLastSelectedIndex, rectangle);
                else
                    GetSelectedTextRectangle(i, mCopiedFirstSelectedIndex, mCopiedLines[i].GetLength(), rectangle);
            } else {
                if (i == mCopiedLastSelectedLine)
                    GetSelectedTextRectangle(i, 0, mCopiedLastSelectedIndex, rectangle);
                else
                    GetSelectedTextRectangle(i, 0, mCopiedLines[i].GetLength(), rectangle);
            }
            mSelectedBackground.SetRectangle(rectangle);
            result = GetRasterizer()->Draw(&mSelectedBackground, GetScreenIndex());
        }
    }
    if (mCopiedHasIMEText == true) {
        U32 byte = 0;
        for (U32 line = mCopiedFirstIMELine; line <= mCopiedLastIMELine; line++) {
            U32 i;
            if (line == mCopiedFirstIMELine)
                i = mCopiedFirstIMEIndex;
            else
                i = 0;
            while (i <= (line == mCopiedLastIMELine ? mCopiedLastIMEIndex : mCopiedLines[line].GetLength())) {
                float left;
                const char *character;
                text.CopyString(mCopiedLines[line], i);
                mCopiedText->SetText(text);
                left = mCopiedText->GetTextExtent().GetWidth() + mCopiedTextRectangle.GetLeft();
                character = _tcsninc(mCopiedLines[line], i);
                text.CopyString(character, 1);
                if ((mCopiedIMEAttributes[(int)byte] == ATTR_TARGET_CONVERTED
                     || mCopiedIMEAttributes[(int)byte] == ATTR_TARGET_NOTCONVERTED)
                    && mCopiedTextRectangle.GetRight() > left) {
                    float right;
                    U32 screen;
                    underline.SetStartPoint(GE2DPoint(left, (line + 1) * mCopiedText->GetFont()->GetHeight()
                                                                + mCopiedTextRectangle.GetTop() - 1.0f));
                    mCopiedText->SetText(text);
                    underline.SetColor(mCopiedIMETextColor);
                    if (mCopiedText->GetTextExtent().GetWidth() + left < mCopiedTextRectangle.GetRight())
                        right = mCopiedText->GetTextExtent().GetWidth() + left;
                    else
                        right = mCopiedTextRectangle.GetRight();
                    underline.GetStartPoint(start);
                    underline.SetEndPoint(GE2DPoint(right, start.GetY()));
                    screen = GetScreenIndex();
                    result = GetRasterizer()->Draw(&underline, 1, screen);
                }
                byte += _tcsnbcnt(text, 1);
                i++;
            }
        }
    }
    if (mCopiedCursorOn) {
        U32 screen = GetScreenIndex();
        GELine *cursor = mCursor;
        result = GetRasterizer()->Draw(cursor, 1, screen);
    }
    return result;
}

S32 UIEditBox::DrawText()
{
    UWideString text;
    U32 i = 0;
    S32 result;
    std::vector<UWideString>::iterator at;

    mDrawCount--;
    at = mCopiedLines.begin();
    result = keseOK;
    for (; at < mCopiedLines.end(); ++at, i++) {
        float top;
        mCopiedText->SetText(*at);
        top = i * mCopiedText->GetFont()->GetHeight() + mCopiedTextRectangle.GetTop();
        mCopiedText->SetLocation(GE2DPoint(mCopiedTextRectangle.GetLeft(), top));
        result = mForm->DrawClippedText(mCopiedTextRectangle, mCopiedText, this);
        if (mCopiedHasIMEText == true && i >= mCopiedFirstIMELine && i <= mCopiedLastIMELine) {
            const char *part;
            GEColor color;
            if (mCopiedFirstIMELine == i) {
                text.CopyString(mCopiedLines[i], mCopiedFirstIMEIndex);
                mCopiedText->SetText(text);
                mCopiedText->SetLocation(
                    GE2DPoint(mCopiedText->GetTextExtent().GetRight() + mCopiedTextRectangle.GetLeft(), top));
            }
            text = mCopiedLines[i];
            if (mCopiedLastIMELine == i) {
                char *end = _tcsninc(text, mCopiedLastIMEIndex);
                _tcscpy(end, "\0");
            }
            if (mCopiedFirstIMELine == i)
                part = _tcsninc(text, mCopiedFirstIMEIndex);
            else
                part = text;
            color = mCopiedText->GetFgColor();
            mCopiedText->SetFgColor(mCopiedIMETextColor);
            mCopiedText->SetText(UWideString(part));
            result = mForm->DrawClippedText(mCopiedTextRectangle, mCopiedText, this);
            mCopiedText->SetFgColor(color);
        }
    }
    if (mHasScrollBar)
        result = mScrollBar->DrawText();
    return result;
}

void UIEditBox::GetLocationFromIndex(U32 index, U32 line, GE2DPoint &location) const
{
    UWideString before;
    UWideString password;
    const char *text;
    char *end;

    if (!mIsPasswordBox) {
        text = _tcsninc(mLines[mCaretLine], mStartingDisplayIndex);
    } else {
        password.Clear();
        for (U32 i = 0; i < mLines[mCaretLine].GetLength(); i++)
            password += UWideString("*");
        text = _tcsninc(password, mStartingDisplayIndex);
    }
    before.CopyString(text, index - mStartingDisplayIndex);
    end = _tcsninc(before, index - mStartingDisplayIndex);
    _tcscpy(end, "");
    mText->SetText(before);
    location = GE2DPoint(mText->GetTextExtent().GetWidth() + mTextRectangle.GetLeft(), mTextRectangle.GetTop());
    if (mScrollBar != 0)
        location.SetY((line - mScrollBar->GetSlider()->GetCurrentRangeValue()) * mText->GetFont()->GetHeight()
                      + mTextRectangle.GetTop());
}

void UIEditBox::GetSelectedText(UWideString &text) const
{
    if (mIsTextSelected) {
        U32 firstLine;
        U32 firstIndex;
        U32 lastLine;
        U32 lastIndex;

        if (mCaretLine == mSelectionLine) {
            firstLine = mCaretLine;
            lastLine = mCaretLine;
            if (mCaretIndex < mSelectionIndex) {
                firstIndex = mCaretIndex;
                lastIndex = mSelectionIndex;
            } else {
                firstIndex = mSelectionIndex;
                lastIndex = mCaretIndex;
            }
        } else if (mCaretLine < mSelectionLine) {
            lastLine = mSelectionLine;
            lastIndex = mSelectionIndex;
            firstLine = mCaretLine;
            firstIndex = mCaretIndex;
        } else {
            firstLine = mSelectionLine;
            lastLine = mCaretLine;
            firstIndex = mSelectionIndex;
            lastIndex = mCaretIndex;
        }
        GetText(firstLine, lastLine, firstIndex, lastIndex, text);
    }
}

void UIEditBox::GetSelectedTextRectangle(U32 line, U32 first, U32 last, GERectangle &rectangle) const
{
    UWideString text;
    S32 height = mCopiedText->GetFont()->GetHeight();
    const char *selected;

    rectangle.SetTop(line * height + mTextRectangle.GetTop());
    rectangle.SetBottom(rectangle.GetTop() + height);
    text.CopyString(mCopiedLines[line], first);
    mCopiedText->SetText(text);
    rectangle.SetLeft(mCopiedText->GetTextExtent().GetWidth() + mTextRectangle.GetLeft());
    selected = _tcsninc(mCopiedLines[line], first);
    text.CopyString(selected, last - first);
    mCopiedText->SetText(text);
    rectangle.SetRight(mCopiedText->GetTextExtent().GetWidth() + rectangle.GetLeft());
    rectangle.And(mTextRectangle);
}

void UIEditBox::GetText(U32 firstLine, U32 lastLine, U32 firstIndex, U32 lastIndex, UWideString &text) const
{
    UWideString last;

    if (firstLine == lastLine) {
        const char *part = _tcsninc(mLines[firstLine], firstIndex);
        text.CopyString(part, lastIndex - firstIndex);
    } else {
        if (firstIndex == mLines[firstLine].GetLength()) {
            text = "";
        } else {
            const char *part = _tcsninc(mLines[firstLine], firstIndex);
            text.CopyString(part, mLines[firstLine].GetLength() - firstIndex);
        }
        for (U32 i = firstLine + 1; i < lastLine; i++)
            text += mLines[i];
        if (lastIndex == mLines[lastLine].GetLength()) {
            text += mLines[lastLine];
        } else {
            last.CopyString(mLines[lastLine], lastIndex);
            text += last;
        }
    }
}

void UIEditBox::IncrementCaretPos(S32 count)
{
    GE2DPoint location;

    while (count > 0) {
        S32 index = mCaretIndex + count;
        if (index < mLines[mCaretLine].GetLength()) {
            mCaretIndex = index;
            break;
        }
        if (index == mLines[mCaretLine].GetLength()) {
            if (mCaretLine < mLines.size() - 1) {
                mCaretLine++;
                mCaretIndex = 0;
            } else {
                mCaretIndex = index;
            }
            break;
        }
        if (mCaretLine >= mLines.size() - 1) {
            mCaretIndex = mLines[mCaretLine].GetLength();
            break;
        }
        index = mCaretIndex - mLines[mCaretLine].GetLength();
                    count += index;
                    mCaretIndex = 0;
                    mCaretLine++;
    }
    GetLocationFromIndex(mCaretIndex, mCaretLine, location);
    if (mTextRectangle.GetRight() < location.GetX())
        ScrollRight(count);
    ComputeCaretLocation(true);
    SetDirty(true);
}

void UIEditBox::Paste()
{
    if (IsClipboardFormatAvailable(CF_TEXT) && OpenClipboard(0)) {
        HANDLE memory = GetClipboardData(CF_TEXT);
#ifdef PORT
        UWideString text;               // the original's buffer is never deleted, and may have nothing put in it
#else
        char *text = new char[GlobalSize(memory)];
#endif
        const char *data = (const char *)GlobalLock(memory);
        if (data != 0)
#ifdef PORT
            text = data;
#else
            _tcscpy(text, data);
#endif
        GlobalUnlock(memory);
        CloseClipboard();
        AddChar(text);
    }
}

S32 UIEditBox::MouseLButtonDown()
{
    S32 result = keseOK;

    if (mScrollBar != 0 && mScrollBar->GetRectangle().Contains(GetMouseLocation())) {
        result = mScrollBar->MouseLButtonDown();
        mScrollBarCaptured = true;
        CaptureMouse();
    } else if (!mIsIMEOpen) {
        if (GetTabable() && mForm->GetTabStop() != mIndex)
            mForm->SetTabStop(mIndex);
        CalculateCaretFromMouseLocation(mCaretLine, mCaretIndex, GetMouseLocation());
        ComputeCaretLocation(true);
        mIsSelecting = true;
        mSelectionIndex = mCaretIndex;
        mSelectionLine = mCaretLine;
        SetupKeyboardForCapture();
        ButtonDown();
        CaptureMouse();
    }
    mCursorTimer->Stop();
    return result;
}

S32 UIEditBox::MouseLButtonDoublePressed()
{
    S32 result = keseOK;

    if (mTextRectangle.Contains(mForm->GetMouseLocation())) {
        SelectText();
    } else {
        mIsLeftMouseButtonDown = true;
        result = MouseLButtonDown();
    }
    return result;
}

S32 UIEditBox::MouseLButtonUp()
{
    S32 result = keseOK;

    if (mScrollBarCaptured) {
        result = mScrollBar->MouseLButtonUp();
        mScrollBarCaptured = false;
    } else {
        mIsSelecting = false;
    }
    mCursorTimer->Start();
    ReleaseCapturedMouse();
    return result;
}

S32 UIEditBox::MouseMove(const GE2DPoint &location)
{
    S32 result = keseOK;

    if (mScrollBarCaptured) {
        result = mScrollBar->MouseMove(location);
    } else if (mIsSelecting) {
        CalculateCaretFromMouseLocation(mCaretLine, mCaretIndex, location);
        mIsTextSelected = mSelectionLine != mCaretLine || mSelectionIndex != mCaretIndex;
        if (!mTextRectangle.Contains(location)) {
            U32 count;
            if (mScrollTimer->GetIsRunning()) {
                count = mScrollTimer->Poll();
            } else {
                mScrollTimer->Start();
                count = 1;
            }
            if (count > 0) {
                if (mIsSingleLine) {
                    if (location.GetX() < mTextRectangle.GetLeft()) {
                        for (U32 i = 0; i < count; i++)
                            DecrementCaretPos();
                    } else if (location.GetX() > mTextRectangle.GetRight()) {
                        IncrementCaretPos(count);
                    } else {
                        mScrollTimer->Stop();
                    }
                } else {
                    if (location.GetY() < mTextRectangle.GetTop() && mCaretLine > 0) {
                        if ((S32)(mCaretLine - count) < 0)
                            mCaretLine = 0;
                        else
                            mCaretLine -= count;
                        SetIndexFromUpDownOffset();
                        ComputeCaretLocation(false);
                    } else if (location.GetY() > mTextRectangle.GetBottom() && mCaretLine < mLines.size() - 1) {
                        if (mCaretLine + count >= mLines.size())
                            mCaretLine = mLines.size() - 1;
                        else
                            mCaretLine += count;
                        SetIndexFromUpDownOffset();
                        ComputeCaretLocation(false);
                    } else {
                        mScrollTimer->Stop();
                    }
                }
            }
        }
    }
    return result;
}

S32 UIEditBox::OpenIMECompositionString()
{
    if (!mIsNumeric) {
        if (!mIsIMEOpen) {
            DeleteSelectedText();
            mIMEIndex = mCaretIndex;
            mIsIMEOpen = true;
            mIMELine = mCaretLine;
        }
        return keseOK;
    }
    return 9;
}

void UIEditBox::ProcessDownKey()
{
    if (mCaretLine < mLines.size() - 1) {
        mCaretLine++;
        SetIndexFromUpDownOffset();
    }
    ComputeCaretLocation(false);
}

void UIEditBox::ProcessEndKey()
{
    mCaretIndex = mLines[mCaretLine].GetLength();
    if (_tcschr(mLines[mCaretLine], '\n') != 0)
        mCaretIndex--;
    if (mIsSingleLine)
        ComputeDrawingIndex();
    ComputeCaretLocation(true);
    SetDirty(true);
}

void UIEditBox::ProcessEnterKey()
{
    UWideString text;
    UWideString empty;

    if (!mIsSingleLine) {
        const char *rest;
        if (mIsTextSelected)
            DeleteSelectedText();
        if (mCaretLine == mLines.size() - 1)
            mLines.insert(mLines.begin() + (mCaretLine + 1), empty);
        if (mLines[mCaretLine].GetLength() > 0) {
            text = mLines.begin()[mCaretLine];
            mLines[mCaretLine].InsertString("\n", mCaretIndex, true);
            rest = _tcsninc(text, mCaretIndex);
        } else {
            mLines[mCaretLine] = "\n";
            rest = _tcsinc(mLines[mCaretLine]);
        }
        mCaretLine++;
        mCaretIndex = 0;
        AddChar(rest);
        ComputeCaretLocation(true);
    } else {
        FireTriggerEvent(kTriggerEnter);
    }
}

void UIEditBox::ProcessHomeKey()
{
    mStartingDisplayIndex = 0;
    mCaretIndex = 0;
    ComputeCaretLocation(true);
    SetDirty(true);
}

bool UIEditBox::ProcessControlInput(bool acts)
{
    bool isPressed = false;
    ISEntity *key;

    SPEND(4, mLines.size());
    if (CutKeyPressed()) {
        isPressed = true;
        if (acts)
            Cut();
    }
    if (CopyKeyPressed()) {
        isPressed = true;
        if (acts)
            Copy();
    }
    if (PasteKeyPressed()) {
        isPressed = true;
        if (acts)
            Paste();
    }
    if (HomeKeyPressed()) {
        mIsTextSelected = false;
        isPressed = true;
        mCaretLine = 0;
        ProcessHomeKey();
    }
    if (EndKeyPressed()) {
        mIsTextSelected = false;
        isPressed = true;
        mCaretLine = mLines.size() - 1;
        ProcessEndKey();
    }
    gISKeyboard->GetEntity(0x1e, key);              // A
    if (key->JustPressed())
        SelectText();
    gISKeyboard->GetEntity(0x26, key);              // L
    if (key->JustPressed()) {
        mIsTextSelected = false;
        mCaretIndex = 0;
        mStartingDisplayIndex = 0;
        if (mCaretLine == mLines.size() - 1) {
            mLines[mCaretLine] = "";
            ComputeCaretLocation(true);
        } else {
            DeleteLine(mCaretLine);
        }
    }
    if (!mIsSingleLine) {
        if (DownKeyPressed()) {
            mIsTextSelected = false;
            isPressed = true;
            if (acts) {
                S32 value = mScrollBar->GetSlider()->GetCurrentRangeValue();
                if (value < mScrollBar->GetSlider()->GetMaxRange())
                    mScrollBar->SetCurrentRangeValue(value + 1);
            }
        }
        if (UpKeyPressed()) {
            mIsTextSelected = false;
            isPressed = true;
            if (acts) {
                S32 value = mScrollBar->GetSlider()->GetCurrentRangeValue();
                if (value > 0)
                    mScrollBar->SetCurrentRangeValue(value - 1);
            }
        }
        gISKeyboard->GetEntity(0x1c, key);          // Enter
        if (key->JustPressed())
            FireTriggerEvent(kTriggerEnter);
    }
    return isPressed;
}

bool UIEditBox::ProcessInput(bool acts)
{
    bool isPressed = false;

    if (ShiftKeyPressed()) {
        if (!mIsIMEOpen)
            isPressed = ProcessShiftInput(acts);
    } else if (sControlKey->GetValue() != 0) {
        if (!mIsIMEOpen)
            isPressed = ProcessControlInput(acts);
    } else {
        if (sBackSpaceKey->GetValue() != 0) {
            isPressed = true;
            if (!mIsIMEOpen && acts) {
                if (mIsTextSelected)
                    DeleteSelectedText();
                else
                    BackSpaceChar();
            }
        }
        if (DeleteKeyPressed()) {
            isPressed = true;
            if (!mIsIMEOpen && acts) {
                if (mIsTextSelected)
                    DeleteSelectedText();
                else
                    DeleteChar();
            }
        }
        if (RightKeyPressed()) {
            isPressed = true;
            if (!mIsIMEOpen) {
                mIsTextSelected = false;
                if (acts)
                    IncrementCaretPos(1);
            }
        }
        if (LeftKeyPressed()) {
            isPressed = true;
            if (!mIsIMEOpen) {
                mIsTextSelected = false;
                if (acts)
                    DecrementCaretPos();
            }
        }
        if (HomeKeyPressed()) {
            isPressed = true;
            if (!mIsIMEOpen) {
                mIsTextSelected = false;
                ProcessHomeKey();
            }
        }
        if (EndKeyPressed()) {
            isPressed = true;
            if (!mIsIMEOpen) {
                mIsTextSelected = false;
                ProcessEndKey();
            }
        }
        if (!mIsSingleLine) {
            if (UpKeyPressed()) {
                isPressed = true;
                if (!mIsIMEOpen) {
                    mIsTextSelected = false;
                    if (acts)
                        ProcessUpKey();
                }
            } else if (DownKeyPressed()) {
                isPressed = true;
                if (!mIsIMEOpen) {
                    mIsTextSelected = false;
                    if (acts)
                        ProcessDownKey();
                }
            }
            if (EnterKeyPressed()) {
                isPressed = true;
                if (!mIsIMEOpen && acts)
                    ProcessEnterKey();
            }
        }
    }
    return isPressed;
}

bool UIEditBox::ProcessShiftInput(bool acts)
{
    bool isPressed = false;

    if (!mIsTextSelected) {
        mSelectionIndex = mCaretIndex;
        mSelectionLine = mCaretLine;
    }
    if (CutKeyPressed()) {
        isPressed = true;
        if (acts)
            Cut();
    }
    if (CopyKeyPressed()) {
        isPressed = true;
        if (acts)
            Copy();
    }
    if (PasteKeyPressed()) {
        isPressed = true;
        if (acts)
            Paste();
    }
    if (!isPressed) {
        if (sBackSpaceKey->GetValue() != 0) {
            isPressed = true;
            if (acts) {
                if (mIsTextSelected)
                    DeleteSelectedText();
                else
                    BackSpaceChar();
            }
        }
        if (DeleteKeyPressed()) {
            isPressed = true;
            if (acts) {
                if (mIsTextSelected)
                    DeleteSelectedText();
                else
#ifdef PORT
                    DeleteChar();
#else
                    BackSpaceChar();
#endif
            }
        }
        if (RightKeyPressed()) {
            isPressed = true;
            if (acts)
                IncrementCaretPos(mCharScroll);
            mIsTextSelected = mSelectionLine != mCaretLine || mSelectionIndex != mCaretIndex;
        }
        if (LeftKeyPressed()) {
            isPressed = true;
            if (acts)
                DecrementCaretPos();
            mIsTextSelected = mSelectionLine != mCaretLine || mSelectionIndex != mCaretIndex;
        }
        if (HomeKeyPressed()) {
            isPressed = true;
            ProcessHomeKey();
            mIsTextSelected = mSelectionLine != mCaretLine || mSelectionIndex != mCaretIndex;
        }
        if (EndKeyPressed()) {
            isPressed = true;
            ProcessEndKey();
            mIsTextSelected = mSelectionLine != mCaretLine || mSelectionIndex != mCaretIndex;
        }
        if (!mIsSingleLine) {
            if (DownKeyPressed()) {
                isPressed = true;
                if (acts && mCaretLine < mLines.size() - 1) {
                    mCaretLine++;
                    SetIndexFromUpDownOffset();
                    ComputeCaretLocation(false);
                }
                mIsTextSelected = mSelectionLine != mCaretLine || mSelectionIndex != mCaretIndex;
            }
            if (UpKeyPressed()) {
                isPressed = true;
                if (acts && mCaretLine > 0) {
                    mCaretLine--;
                    SetIndexFromUpDownOffset();
                    ComputeCaretLocation(false);
                }
                mIsTextSelected = mSelectionLine != mCaretLine || mSelectionIndex != mCaretIndex;
            }
        }
    }
    return isPressed;
}

void UIEditBox::ProcessUpKey()
{
    if (mCaretLine > 0) {
        mCaretLine--;
        SetIndexFromUpDownOffset();
    }
    ComputeCaretLocation(false);
}

void UIEditBox::ScrollLeft()
{
    GE2DPoint location;
    U32 count = mCharScroll;

    mStartingDisplayIndex = mCaretIndex;
    while (--count != 0) {
        mStartingDisplayIndex--;
        GetLocationFromIndex(mCaretIndex, mCaretLine, location);
        if (mStartingDisplayIndex < 0 || mTextRectangle.GetRight() == location.GetX()) {
            mStartingDisplayIndex++;
            break;
        }
    }
}

void UIEditBox::ScrollRight(S32 count)
{
    S32 index = mCaretIndex;

    mCaretIndex += count;
    if (mCaretIndex > (S32)mLines[mCaretLine].GetLength())
        mCaretIndex = mLines[mCaretLine].GetLength();
    SetCaretLocation(mCaretIndex, 0);
    mCaretIndex = index;
    if (mCaretIndex < mStartingDisplayIndex)
        mCaretIndex = mStartingDisplayIndex;
}

void UIEditBox::ReleaseCapturedKeyboard()
{
    U32 screen = GetScreenIndex();
    GEWindow *window = GetRasterizer()->GetWindow(screen);

    if (mIsIMEOpen == true) {
        HIMC context;
        RemoveIMECompositionString();
        context = ImmGetContext(window->GetOSRepresentation());
        if (context != 0) {
            ImmNotifyIME(context, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
            ImmReleaseContext(window->GetOSRepresentation(), context);
        }
        mIsIMEOpen = false;
    }
    mIsAlwaysDirty = mWasAlwaysDirty;
    UIControl::ReleaseCapturedKeyboard();
}

void UIEditBox::RemoveIMECompositionString()
{
    SetCaretLocation(mIMEIndex, mIMELine);
    for (; mIMELength > 0; mIMELength--)
        DeleteChar();
}

void UIEditBox::SelectText()
{
    if (!mIsIMEOpen && mLines.size() > 0)
        SelectText(0, mLines[mLines.size() - 1].GetLength(), 0, mLines.size() - 1);
}

void UIEditBox::SelectText(U32 caretIndex, U32 otherIndex, U32 caretLine, U32 otherLine)
{
    if (!mIsIMEOpen) {
        mCaretIndex = caretIndex;
        mCaretLine = caretLine;
        mSelectionIndex = otherIndex;
        mSelectionLine = otherLine;
        if (mIsSingleLine)
            ComputeDrawingIndex();
        ComputeCaretLocation(true);
        mIsTextSelected = mSelectionLine != mCaretLine || mSelectionIndex != mCaretIndex;
        SetDirty(true);
    }
}

void UIEditBox::SetCaretLocation(U32 index, U32 line)
{
    mCaretLine = line;
    mCaretIndex = index;
    ComputeDrawingIndex();
    ComputeCaretLocation(true);
    SetDirty(true);
}

void UIEditBox::SetIndexFromUpDownOffset()
{
    UWideString character;
    const char *text = _tcsninc(mLines[mCaretLine], mStartingDisplayIndex);
    float width = 0.0f;
    S32 length = mLines[mCaretLine].GetLength();

    if (_tcschr(text, '\n') != 0)
        length--;
    for (mCaretIndex = mStartingDisplayIndex; mCaretIndex < length; mCaretIndex++) {
        character = "";
        character.CopyString(text, 1);
        mText->SetText(character);
        width += mText->GetTextExtent().GetWidth();
        if (width > mUpDownOffset)
            break;
        text = _tcsinc(text);
    }
    SetDirty(true);
}

void UIEditBox::SetLocation(const GE2DPoint &location)
{
    U32 width = UMFloor(mTextRectangle.GetWidth());
    U32 height = UMFloor(mTextRectangle.GetHeight());

    UIControl::SetLocation(location);
    mTextRectangle.SetTop(mRectangle.GetTop() + mBorderThickness);
    mTextRectangle.SetLeft(mRectangle.GetLeft() + mBorderThickness);
    mTextRectangle.SetRight(mTextRectangle.GetLeft() + width);
    mTextRectangle.SetBottom(mTextRectangle.GetTop() + height);
    if (mScrollBar != 0)
        mScrollBar->SetLocation(mTextRectangle.GetTopRight());
}

void UIEditBox::SetText(const UWideString &text)
{
    DeleteText();
    AddChar(text);
    mCaretLine = 0;
    SetCaretLocation(0, 0);
    SetDirty(true);
}

void UIEditBox::SetupKeyboardForCapture()
{
    mCursorOn = true;
    CaptureKeyboard();
    mWasAlwaysDirty = mIsAlwaysDirty;
    mIsAlwaysDirty = true;
}

void UIEditBox::TabbedFrom()
{
    U32 screen = GetScreenIndex();
    GEWindow *window = GetRasterizer()->GetWindow(screen);
    HIMC context;

    mCursorTimer->Stop();
    mCursorOn = false;
    SetBgOpacity(mUntabbedBgOpacity);
    mIsTextSelected = false;
    mIsSelecting = false;
    mScrollBarCaptured = false;
    ReleaseCapturedKeyboard();
    ReleaseCapturedMouse();
    context = ImmGetContext(window->GetOSRepresentation());
    if (context != 0) {
        ImmNotifyIME(context, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
        ImmReleaseContext(window->GetOSRepresentation(), context);
    }
    SetDirty(true);
}

void UIEditBox::TabbedTo()
{
    U32 screen = GetScreenIndex();
    GEWindow *window = GetRasterizer()->GetWindow(screen);
    HIMC context;

    mCursorTimer->Start();
    mUntabbedBgOpacity = GetBgOpacity();
    SetBgOpacity(1.0f);
    SetupKeyboardForCapture();
    context = ImmGetContext(window->GetOSRepresentation());
    if (context != 0) {
        ImmNotifyIME(context, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
        ImmReleaseContext(window->GetOSRepresentation(), context);
    }
    SetDirty(true);
}

S32 UIEditBox::UpdateKeyboard()
{
    bool acts = false;

    if (!mIsIMEOpen && mIsSingleLine && (sEnterKey->JustPressed() || sNumEnterKey->JustPressed())) {
        ProcessEnterKey();
        mIsKeyHeld = false;
        mDelayTimer->Stop();
        mRepeatTimer->Stop();
        mCursorTimer->Start();
    } else {
        if (mDelayTimer->GetIsRunning()) {
            if (mDelayTimer->Poll() != 0) {
                mDelayTimer->Stop();
                mRepeatTimer->Start();
                acts = true;
            }
        } else if (mRepeatTimer->GetIsRunning()) {
            if (mRepeatTimer->Poll() != 0)
                acts = true;
        } else {
            acts = true;
        }
        if (ProcessInput(acts)) {
            if (!mIsKeyHeld)
                mDelayTimer->Start();
            mIsKeyHeld = true;
            if (!mCursorOn)
                SetDirty(true);
            mCursorTimer->Stop();
            mCursorOn = true;
        } else {
            mIsKeyHeld = false;
            mDelayTimer->Stop();
            mRepeatTimer->Stop();
            mCursorTimer->Start();
        }
    }
    return keseOK;
}

S32 UIEditBox::UpdateTranslatedKey(const char *character, short repeatCount)
{
    short count = repeatCount;
    while (count-- > 0) {
        if (!mIsIMEOpen) {
            AddChar(character);
            IncrementCaretPos(1);
        } else {
            SetCaretLocation(mIMEIndex, mIMELine);
            AddChar(character);
            IncrementCaretPos(1);
            mIMEIndex = mCaretIndex;
            mIMELine = mCaretLine;
        }
    }
    mCursorTimer->Stop();
    mCursorTimer->Start();
    mCursorOn = true;
    return keseOK;
}
