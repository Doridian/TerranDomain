#include "UIStatusBar.h"

#include "ErrorSystem.h"
#include "GERasterizer.h"
#include "UIForm.h"

UIStatusBar::UIStatusBar(U32 id, const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness)
    : UIControl(kControlStatusBar, id, rectangle, form, index, borderThickness)
{
    mMinRange = 0;
    mMaxRange = 0;
    mCurrentRangeValue = 0;
    mText = 0;
    mCopiedText = 0;
    mCopiedHasText = false;
    mFocusedTextColor = GEColor(1.0f, 1.0f, 1.0f);
    mBar.SetRectangle(GERectangle(rectangle.GetLeft() - 0.5f, rectangle.GetTop() - 0.5f,
                                  rectangle.GetRight() + 0.5f, rectangle.GetBottom() + 0.5f));
    mBar.SetOpacity(1.0f);
    mBar.SetColor(GEColor(0.0f, 0.0f, 0.0f));
    mTextRectangle.SetLeft(mRectangle.GetLeft() + borderThickness);
    mTextRectangle.SetTop(mRectangle.GetTop() + borderThickness);
    mTextRectangle.SetRight(mRectangle.GetRight() - borderThickness);
    mTextRectangle.SetBottom(mRectangle.GetBottom() - borderThickness);
}

UIStatusBar::~UIStatusBar()
{
    if (mText != 0) {
        delete mText;
        delete mCopiedText;
    }
}

void UIStatusBar::ChangeFont(GEFont *font)
{
    if (mText != 0) {
        mText->SetFont(font);
        mCopiedText->SetFont(font);
    }
}

S32 UIStatusBar::CopyData()
{
    GERectangle rectangle;
    U32 thickness = GetBorderThickness();
    S32 result = UIControl::CopyData();

    mCopiedBar = mBar;
    if (thickness > 0) {
        rectangle = mCopiedBar.GetRectangle();
        rectangle.SetLeft(rectangle.GetLeft() + thickness);
        rectangle.SetRight(rectangle.GetRight() - thickness);
        rectangle.SetTop(rectangle.GetTop() + thickness);
        rectangle.SetBottom(rectangle.GetBottom() - thickness);
        mCopiedBar.SetRectangle(rectangle);
    }
    if (mText != 0 && mText->GetText().GetLength() > 0) {
        mCopiedTextRectangle = mTextRectangle;
        if (mText->GetTextExtent().GetWidth() < mCopiedTextRectangle.GetWidth())
            mCopiedTextRectangle.SetLeft(mCopiedTextRectangle.GetWidth() * 0.5f + mCopiedTextRectangle.GetLeft()
                                         - mText->GetTextExtent().GetWidth() * 0.5f);
        if (mText->GetTextExtent().GetHeight() < mCopiedTextRectangle.GetHeight())
            mCopiedTextRectangle.SetTop(mCopiedTextRectangle.GetHeight() * 0.5f + mCopiedTextRectangle.GetTop()
                                        - mText->GetTextExtent().GetHeight() * 0.5f);
        *mCopiedText = *mText;
        mCopiedHasText = true;
    } else {
        mCopiedHasText = false;
    }
    return result;
}

S32 UIStatusBar::DrawPolygons()
{
    S32 result = UIControl::DrawPolygons();
    if (mCopiedBar.GetRectangle().GetWidth() > 0.0f)
        result = GetRasterizer()->Draw(&mCopiedBar, GetScreenIndex());
    return result;
}

S32 UIStatusBar::DrawText()
{
    mDrawCount--;

    S32 result = keseOK;
    if (mCopiedHasText) {
        mCopiedText->SetLocation(mCopiedTextRectangle.GetTopLeft());
        result = GetForm()->DrawClippedText(mCopiedTextRectangle, mCopiedText, this);
    }
    return result;
}

void UIStatusBar::SetCurrentRangeValue(S32 value)
{
    GERectangle rectangle;
    float part;
    float width;

    if (value < mMinRange)
        value = mMinRange;
    else if (value > mMaxRange)
        value = mMaxRange;
    if (mMaxRange == mMinRange)
        part = 0.0f;
    else
        part = ((float)value - (float)mMinRange) / ((float)mMaxRange - (float)mMinRange);
    width = GetWidth() * part;
    width = part > 0.0f && width < 1.0f ? 1.0f : width;
    rectangle = mBar.GetRectangle();
    rectangle.SetRight(rectangle.GetLeft() + width);
    mBar.SetRectangle(rectangle);
    if (mCurrentRangeValue != value) {
        mCurrentRangeValue = value;
        SetDirty(true);
    }
}

void UIStatusBar::SetLocation(const GE2DPoint &location)
{
    UIControl::SetLocation(location);
    mBar.SetRectangle(GERectangle(mRectangle.GetTopLeft(), GE2DPoint(mRectangle.GetRight() + 1.0f,
                                                                     mRectangle.GetBottom() + 1.0f)));
    SetCurrentRangeValue(mCurrentRangeValue);
    mTextRectangle.SetLeft(mRectangle.GetLeft() + GetBorderThickness());
    mTextRectangle.SetTop(mRectangle.GetTop() + GetBorderThickness());
    mTextRectangle.SetRight(mRectangle.GetRight() - GetBorderThickness());
    mTextRectangle.SetBottom(mRectangle.GetBottom() - GetBorderThickness());
}

void UIStatusBar::SetRange(U32 least, U32 most)
{
    mMinRange = least;
    mMaxRange = most;
    SetCurrentRangeValue(least);
}

void UIStatusBar::SetText(const UWideString &text, GEFont *font)
{
    if (mText == 0) {
        mText = new GEText(font);
        mCopiedText = new GEText(font);
    }
    mText->SetText(text);
    SetDirty(true);
}
