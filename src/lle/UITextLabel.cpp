#include "UITextLabel.h"

#include <ctype.h>
#include <string.h>
#include <tchar.h>

#include "ErrorSystem.h"
#include "GEFont.h"
#include "UIForm.h"
#include "UMath.h"
#ifdef PORT
#include "../common/Look.h"
#endif

// to spare beside the text when the control is as large as it
const float kFitMargin = 6.0f;

#ifdef PORT
#define kScrollBarWidth ((int)LookGetTextSize(20))
#else
enum {
    kScrollBarWidth = 20
};
#endif

UITextLabel::UITextLabel(const UWideString &text, GEFont *font, U32 id, const GERectangle &rectangle, UIForm *form,
                         U32 style, U32 index, U32 borderThickness)
    : UIControl(kControlTextLabel, id, rectangle, form, index, borderThickness)
{
    mHasNewSize = false;
    mStyle = style;
    mScrollBar = 0;
    mScrollBarBgColor = GEColor(0.0f, 0.0f, 0.0f);
    mAlignment = kTextLeft;
    mScrollBarBgOpacity = 0.0f;
    mCopiedLastLine = 0;
    mBorderType = kBorderSunken;
    mFitRectToText = false;
    mIsScrollBarHidden = false;
    mCopiedHasScrollBar = false;
    mWholeRectangle = mRectangle;
    mTextRectangle.SetLeft(mRectangle.GetLeft() + borderThickness + 1.0f);
    mTextRectangle.SetTop(mRectangle.GetTop() + borderThickness + 1.0f);
    mTextRectangle.SetBottom(mRectangle.GetBottom() - borderThickness - 1.0f);
    mTextRectangle.SetRight(mRectangle.GetRight() - borderThickness - 1.0f);

    mText = new GEText(font);
    mCopiedText = new GEText(font);
    mNumberLinesDisplayed =
        UMFloor((rectangle.GetHeight() - GetBorderThickness() * 2) / mText->GetFont()->GetHeight());
    if (mNumberLinesDisplayed == 0)
        mNumberLinesDisplayed = 1;
    if (mStyle == kLabelMultiLine) {
        mTextRectangle.SetRight(mRectangle.GetRight() - kScrollBarWidth - 1.0f);
        mScrollBarRectangle = GERectangle(mRectangle.GetRight() - kScrollBarWidth + 1.0f, mRectangle.GetTop(),
                                          mRectangle.GetRight(), mRectangle.GetBottom());
        mCopiedLines = new UWideString[mNumberLinesDisplayed];
    } else {
        mCopiedLines = new UWideString[1];
    }
    SetText(text, true);
}

UITextLabel::~UITextLabel()
{
    for (U32 i = 0; i < mLines.size(); i++)
        delete mLines[i];
    mLines.clear();
    delete mScrollBar;
    delete mText;
    delete mCopiedText;
    delete[] mCopiedLines;
}

void UITextLabel::AppendText(const UWideString &text)
{
    SetText(text, false);
}

void UITextLabel::ChangeFont(GEFont *font)
{
    if (mText != 0) {
        mCopiedText->SetFont(font);
        mText->SetFont(font);
        ComputeTextLabelRect();
    }
}

void UITextLabel::CheckScrollBar()
{
    if (mScrollBar != 0 && !mIsScrollBarHidden) {
        if (mLines.size() <= mNumberLinesDisplayed) {
            mIsScrollBarHidden = true;
            SetDirty(true);
            SetBgRectangle(mRectangle);
        } else {
            mScrollBar->SetRange(0, mLines.size() - mNumberLinesDisplayed);
        }
    } else if (mLines.size() > mNumberLinesDisplayed) {
        if (mScrollBar == 0) {
            mScrollBar = new UIScrollBar(GetId(), mScrollBarRectangle.GetTopLeft(),
                                         (mScrollBarRectangle.GetBottom() + 1.0f) - mScrollBarRectangle.GetTop(),
                                         kSliderVertical, GetForm(), GetIndex(), GetBorderThickness());
            mScrollBar->SetRange(0, mLines.size() - mNumberLinesDisplayed);
            mScrollBar->SetPageSize(mNumberLinesDisplayed > 1 ? mNumberLinesDisplayed - 1 : mNumberLinesDisplayed);
            mScrollBar->SetBgColor(mScrollBarBgColor);
            mScrollBar->SetBgOpacity(mScrollBarBgOpacity);
            SetBgRectangle(mTextRectangle);
        } else {
            mScrollBar->SetRange(0, mLines.size() - mNumberLinesDisplayed);
        }
        mIsScrollBarHidden = false;
    }
    ComputeTextLabelRect();
}

void UITextLabel::ComputeTextLabelRect()
{
    GERectangle rectangle = mWholeRectangle;
    if (mFitRectToText) {
        float width;
        float height;
        if (mStyle == kLabelSingleLine && mLines.size() > 0) {
            mText->SetText(*mLines[0]);
            width = mText->GetTextExtent().GetWidth();
            height = mText->GetTextExtent().GetHeight();
            if (mAlignment == kTextCentered)
                rectangle.SetLeft(rectangle.GetWidth() * 0.5f + rectangle.GetLeft() - width * 0.5f);
            else if (mAlignment == kTextRight)
                rectangle.SetLeft(rectangle.GetRight() - width);
            rectangle.SetTop(rectangle.GetHeight() * 0.5f + rectangle.GetTop() - height * 0.5f);
        } else {
            height = 0.0f;
            width = 0.0f;

            U32 i;
            U32 end;
            if (mScrollBar != 0 && !mIsScrollBarHidden) {
                i = mScrollBar->GetSlider()->GetCurrentRangeValue();
                end = mNumberLinesDisplayed + i;
            } else {
                i = 0;
                end = mLines.size();
            }
            for (; i < end; i++) {
                mText->SetText(*mLines[i]);
                height += mText->GetTextExtent().GetHeight();
                if (mText->GetTextExtent().GetWidth() > width)
                    width = mText->GetTextExtent().GetWidth();
            }
        }
        rectangle.SetRight(rectangle.GetLeft() + kFitMargin + width);
        rectangle.SetBottom(rectangle.GetTop() + height);
        if (rectangle != mRectangle) {
            SetRectangle(rectangle);
            SetDirty(true);
        }
    }
}

S32 UITextLabel::CopyData()
{
    *mCopiedText = *mText;
    mCopiedTextRectangle = mTextRectangle;
    if (mStyle == kLabelSingleLine) {
        if (mLines.size() > 0)
            mCopiedText->SetText(*mLines[0]);
        else
            mCopiedText->SetText("");

        KEPT left;
        if (mAlignment == kTextLeft) {
            if (mFitRectToText)
                left = mTextRectangle.GetLeft() + kFitMargin * 0.5f;
            else
                left = mTextRectangle.GetLeft();
        } else if (mAlignment == kTextCentered) {
            left = mTextRectangle.GetWidth() * 0.5f + mTextRectangle.GetLeft()
                 - mCopiedText->GetTextExtent().GetWidth() * 0.5f;
        } else {
            left = mTextRectangle.GetRight() - mCopiedText->GetTextExtent().GetWidth();
            if (mFitRectToText)
                left -= kFitMargin * 0.5f;
        }
        mCopiedText->SetLocation(GE2DPoint(left, (mTextRectangle.GetHeight()) * 0.5f + mTextRectangle.GetTop()
                                                     - mCopiedText->GetTextExtent().GetHeight() * 0.5f));
    } else {
        if (mIsScrollBarHidden) {
            delete mScrollBar;
            mIsScrollBarHidden = false;
            mScrollBar = 0;
        }
        if (mHasNewSize)
            RecomputeDisplayRange();

        U32 first;
        U32 end;
        if (mScrollBar != 0) {
            mCopiedHasScrollBar = true;
            first = mScrollBar->GetSlider()->GetCurrentRangeValue();
            end = mNumberLinesDisplayed + first;
            mCopiedLastLine = mNumberLinesDisplayed - 1;
            mScrollBar->CopyData();
        } else {
            first = 0;
            end = mLines.size();
            mCopiedLastLine = mLines.size() - 1;
            mCopiedHasScrollBar = false;
        }
        for (U32 i = 0; first < end; first++, i++)
            mCopiedLines[i] = *mLines[first];
    }
    return UIControl::CopyData();
}

void UITextLabel::DeleteArray()
{
    for (U32 i = 0; i < mLines.size(); i++)
        delete mLines[i];
    mLines.clear();
    SetDirty(true);
    CheckScrollBar();
}

void UITextLabel::DeleteLine(U32 index)
{
    delete mLines[index];
    mLines.erase(mLines.begin() + index);
    CheckScrollBar();
}

S32 UITextLabel::DrawPolygons()
{
    S32 result = UIControl::DrawPolygons();
    if (mCopiedHasScrollBar)
        result = mScrollBar->DrawPolygons();
    return result;
}

S32 UITextLabel::DrawText()
{
    U32 height = mCopiedText->GetFont()->GetHeight();
    GERectangle rectangle;
    S32 result = keseOK;

    mDrawCount--;
    if (mStyle == kLabelSingleLine) {
        result = mForm->DrawClippedText(mCopiedDrawRectangle, mCopiedText, this);
    } else {
        for (S32 i = 0; i <= mCopiedLastLine; i++) {
            mCopiedText->SetText(mCopiedLines[i]);

            KEPT left;
            if (mAlignment == kTextLeft) {
                left = mCopiedTextRectangle.GetLeft();
                if (mFitRectToText)
                    left += kFitMargin * 0.5f;
            } else if (mAlignment == kTextCentered) {
                left = mRectangle.GetWidth() * 0.5f + mCopiedTextRectangle.GetLeft()
                     - mCopiedText->GetTextExtent().GetWidth() * 0.5f;
                if (mScrollBar != 0)
                    left -= mScrollBar->GetCopiedDrawRectangle().GetWidth() * 0.5f;
            } else {
                left = mRectangle.GetRight() - mCopiedText->GetTextExtent().GetWidth();
                if (mFitRectToText)
                    left -= kFitMargin * 0.5f;
            }
            mCopiedText->SetLocation(GE2DPoint(left, i * height + mCopiedTextRectangle.GetTop()));
            rectangle = GERectangle(mCopiedText->GetLocation(),
                                    GE2DPoint(mCopiedTextRectangle.GetRight(),
                                              mCopiedText->GetLocation().GetY() + height));
            result = mForm->DrawClippedText(rectangle, mCopiedText, this);
        }
    }
    if (mCopiedHasScrollBar)
        result = mScrollBar->DrawText();
    return result;
}

S32 UITextLabel::MouseLButtonDown()
{
    S32 result = keseOK;
    if (mScrollBar != 0 && mScrollBarRectangle.Contains(GetMouseLocation())) {
        S32 value = mScrollBar->GetSlider()->GetCurrentRangeValue();
        result = mScrollBar->MouseLButtonDown();
        CaptureMouse();
        if (value != mScrollBar->GetSlider()->GetCurrentRangeValue())
            ComputeTextLabelRect();
    }
    return result;
}

S32 UITextLabel::MouseLButtonUp()
{
    S32 result = keseOK;
    if (mScrollBar != 0) {
        S32 value = mScrollBar->GetSlider()->GetCurrentRangeValue();
        result = mScrollBar->MouseLButtonUp();
        ReleaseCapturedMouse();
        if (value != mScrollBar->GetSlider()->GetCurrentRangeValue())
            ComputeTextLabelRect();
    }
    return result;
}

S32 UITextLabel::MouseMove(const GE2DPoint &location)
{
    S32 result = keseOK;
    if (mScrollBar != 0) {
        S32 value = mScrollBar->GetSlider()->GetCurrentRangeValue();
        result = mScrollBar->MouseMove(location);
        if (value != mScrollBar->GetSlider()->GetCurrentRangeValue())
            ComputeTextLabelRect();
    }
    return result;
}

S32 UITextLabel::MouseWheelTurned(S32 lines)
{
    S32 result = kErrorFailed;
    if (mScrollBar != 0) {
        mScrollBar->IncrementBy(lines);
        result = keseOK;
    }
    return result;
}

U32 UITextLabel::ReadLine(const char *text)
{
    char word[512];
    U32 width = 0;
    U32 count = 0;

    while (_tcscmp(text, "") != 0) {
        S32 length = ReadWord(text, word);
        mText->SetText(word);
        width += UMFloor(mText->GetTextExtent().GetWidth());
        if (width <= mTextRectangle.GetWidth()) {
            count += length;
            text = _tcsninc(text, length);
            if (_tcsncmp(_tcsninc(word, length - 1), "\n", 1) == 0)
                break;
        } else {
            // a word longer than a line: as much of it as there is room for
            if (count == 0) {
                while (length > 0) {
                    length--;

                    char *end = _tcsninc(word, length);
                    _tcscpy(end, "");
                    mText->SetText(word);
                    if ((U32)UMFloor(mText->GetTextExtent().GetWidth()) < UMFloorUnsigned(mTextRectangle.GetWidth())) {
                        count = length;
                        break;
                    }
                }
            }
            break;
        }
    }
    return count;
}

U32 UITextLabel::ReadWord(const char *text, char *word)
{
    U32 count = 0;
    while (_tcscmp(text, "") != 0) {
        if (count++ >= 256)
            break;
        _tcsnccpy(word, text, 1);
        if (_tcsncmp(word, "\n", 1) == 0 || _istspace(_tcsnextc(word)) || _tcsncmp(word, "\t", 1) == 0) {
            word = _tcsinc(word);
            break;
        }
        word = _tcsinc(word);
        text = _tcsinc(text);
    }
    _tcscpy(word, "");
    return count;
}

void UITextLabel::RecomputeDisplayRange()
{
    UWideString text;

    mNumberLinesDisplayed =
        UMFloor((mRectangle.GetHeight() - GetBorderThickness() * 2) / mText->GetFont()->GetHeight());
    if (mNumberLinesDisplayed == 0)
        mNumberLinesDisplayed = 1;
    delete[] mCopiedLines;
    mCopiedLines = new UWideString[mNumberLinesDisplayed];

    text = "";
    for (U32 i = 0; i < GetLineCount(); i++)
        text += GetText(i) + "\n";
    SetText(text, true);
    mIsScrollBarHidden = false;
    mHasNewSize = false;
    SetLocation(mRectangle.GetTopLeft());
    CheckScrollBar();
    *mCopiedText = *mText;
    mCopiedTextRectangle = mTextRectangle;
}

void UITextLabel::SetFitRectToText(bool fitRectToText)
{
    mFitRectToText = fitRectToText;
    ComputeTextLabelRect();
}

void UITextLabel::SetLocation(const GE2DPoint &location)
{
    UIControl::SetLocation(location);
    mScrollBarRectangle = GERectangle(mRectangle.GetRight() - kScrollBarWidth + 1.0f, mRectangle.GetTop(),
                                      mRectangle.GetRight(), mRectangle.GetBottom());
    mTextRectangle.SetLeft(mRectangle.GetLeft() + GetBorderThickness() + 1.0f);
    mTextRectangle.SetTop(mRectangle.GetTop() + GetBorderThickness() + 1.0f);
    mTextRectangle.SetBottom(mRectangle.GetBottom() - GetBorderThickness() - 1.0f);
    mTextRectangle.SetRight(mRectangle.GetRight() - GetBorderThickness() - 1.0f);
    if (mScrollBar != 0) {
        mTextRectangle.SetRight(mTextRectangle.GetRight() - mScrollBarRectangle.GetWidth() - 1.0f);
        mScrollBar->SetLocation(mScrollBarRectangle.GetTopLeft());
    }
}

void UITextLabel::SetRectangle(const GERectangle &rectangle)
{
    UIControl::SetRectangle(rectangle);
    if (!mFitRectToText) {
        mIsScrollBarHidden = true;
        mHasNewSize = true;
    } else {
        mHasNewSize = false;
    }
}

void UITextLabel::SetText(const UWideString &text, bool replaces)
{
    const char *rest = text;
    UWideString *line;

    if (replaces)
        DeleteArray();
    if (mFitRectToText) {
        SetRectangle(mWholeRectangle);
        mForm->RedrawIntersectControls(mWholeRectangle);
    }
    if (mStyle == kLabelSingleLine) {
        line = new UWideString(text);
        mLines.push_back(line);
    } else {
        while (_tcscmp(rest, "") != 0) {
            U32 length = ReadLine(rest);
            if (length == 0)
                break;

            char *characters = new char[length * 2 + 1];
            _tcsnccpy(characters, rest, length);

            char *end = _tcsninc(characters, length - 1);
            if (_tcsncmp(end, "\n", 1) != 0)
                end = _tcsinc(end);
            _tcscpy(end, "");
            line = new UWideString(characters);
            mLines.push_back(line);
            delete characters;
            rest = _tcsninc(rest, length);
        }
    }
    SetDirty(true);
    CheckScrollBar();
}
