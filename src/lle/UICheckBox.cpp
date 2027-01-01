#include "UICheckBox.h"

#include "ErrorSystem.h"
#include "GEBitmap.h"
#include "UIForm.h"
#include "UIManager.h"
#ifdef PORT
#include "../common/Look.h"
#endif

// the box and its picture, in pixels
enum {
    kBoxSize = 20
};

UICheckBox::UICheckBox(U32 id, const UWideString &text, GEFont *font, const GERectangle &rectangle, UIForm *form,
                       U32 index, U32 borderThickness, bool scalesBitmap)
    : UIButton(id, form->GetManager()->GetCheckOff(), 0, form->GetManager()->GetCheckDownOff(),
               GERectangle(rectangle.GetTopLeft(),
                           GE2DPoint(!scalesBitmap && rectangle.GetWidth() <= kBoxSize
                                         ? rectangle.GetLeft() + (kBoxSize - 1) : rectangle.GetRight(),
                                     !scalesBitmap && rectangle.GetHeight() <= kBoxSize
                                         ? rectangle.GetTop() + (kBoxSize - 1) : rectangle.GetBottom())),
               form, index, borderThickness)
{
    mIsChecked = false;
    mIsDisabled = false;
    mTextLabel = 0;
    mHasText = false;
    mScalesBitmap = scalesBitmap;
    if (!mScalesBitmap) {
        KEPT height = rectangle.GetHeight();
        if (height > kBoxSize)
            SetBitmapDrawOffset(GE2DPoint(0.0f, (height - (KEPT)borderThickness * 2.0f) * 0.5f - kBoxSize / 2));
    }
    SetText(text, font);
}

void UICheckBox::ChangeWidth(U32 width)
{
    GERectangle rectangle;
    if (mTextLabel != 0) {
        rectangle = mTextLabel->GetRectangle();
        rectangle.SetRight(rectangle.GetLeft() + width - kBoxSize);
        mTextLabel->SetRectangle(rectangle);
    }
    rectangle = mRectangle;
    rectangle.SetRight(rectangle.GetLeft() + width - 1.0f);
    UIControl::SetRectangle(rectangle);
}

S32 UICheckBox::CopyData()
{
    S32 result = UIButton::CopyData();
    if (mHasText) {
        result = mTextLabel->CopyData();
    } else if (mTextLabel != 0) {
        delete mTextLabel;
        mTextLabel = 0;
    }
    return result;
}

S32 UICheckBox::DrawPolygons()
{
    S32 result;
    if (mScalesBitmap && mCopiedBitmap != 0) {
        float xScale = mCopiedBitmap->GetXScale();
        float yScale = mCopiedBitmap->GetYScale();
        mCopiedBitmap->SetXYScale(
            ((mCopiedDrawRectangle.GetHeight() - GetBorderThickness() * 2) / kBoxSize) * xScale,
            ((mCopiedDrawRectangle.GetHeight() - GetBorderThickness() * 2) / kBoxSize) * yScale);
        result = UIButton::DrawPolygons();
        mCopiedBitmap->SetXYScale(xScale, yScale);
    } else {
        result = UIButton::DrawPolygons();
    }
    if (mTextLabel != 0)
        result = mTextLabel->DrawPolygons();
    return result;
}

S32 UICheckBox::DrawText()
{
    mDrawCount--;

    S32 result = keseOK;
    if (mTextLabel != 0)
        result = mTextLabel->DrawText();
    return result;
}

void UICheckBox::SetChecked(bool isChecked)
{
    if (!mIsDisabled) {
        mIsChecked = isChecked;
        if (isChecked) {
            SetNormalBitmap(mForm->GetManager()->GetCheckOn());
            SetPressedBitmap(mForm->GetManager()->GetCheckDownOn());
        } else {
            SetNormalBitmap(mForm->GetManager()->GetCheckOff());
            SetPressedBitmap(mForm->GetManager()->GetCheckDownOff());
        }
        if (mIsChecked)
            FireTriggerEvent(kTriggerChecked);
        else
            FireTriggerEvent(kTriggerUnchecked);
    }
}

void UICheckBox::SetDisabled(bool isDisabled)
{
    mIsDisabled = isDisabled;
    if (mState != kButtonPressed) {
        mBorderType = kBorderSunken;
        mState = kButtonPressed;
        SetDirty(true);
    }
}

#ifdef PORT
void UICheckBox::ChangeFont(GEFont *font)
{
    if (!mScalesBitmap && LookGetTextSize(kBoxSize) != kBoxSize) {
        mScalesBitmap = true;
        SetBitmapDrawOffset(GE2DPoint(0.0f, 0.0f));
    }
    if (mTextLabel != 0) {
        float left = mRectangle.GetLeft() + GetBorderThickness() + (mScalesBitmap ? mRectangle.GetHeight() : kBoxSize);
        mTextLabel->SetRectangle(GERectangle(left, mRectangle.GetTop() + GetBorderThickness(),
                                             mRectangle.GetRight() - GetBorderThickness(),
                                             mRectangle.GetTop() + (mRectangle.GetHeight() - GetBorderThickness() * 2)));
        mTextLabel->ChangeFont(font);
    }
}
#endif

void UICheckBox::SetLocation(const GE2DPoint &location)
{
    GE2DPoint textLocation;

    UIControl::SetLocation(location);
    if (mTextLabel != 0) {
        if (mScalesBitmap)
            textLocation.SetX(mRectangle.GetLeft() + mRectangle.GetHeight() + GetBorderThickness());
        else
            textLocation.SetX(mRectangle.GetLeft() + GetBorderThickness() + kBoxSize);
        textLocation.SetY(mRectangle.GetTop() + GetBorderThickness());
        mTextLabel->SetLocation(textLocation);
    }
}

void UICheckBox::SetText(const UWideString &text, GEFont *font)
{
    if (text.GetLength() > 0) {
        if (mTextLabel != 0) {
            mTextLabel->SetText(text);
            SetDirty(true);
        } else {
            float left;
            if (mScalesBitmap == true)
                left = mRectangle.GetLeft() + mRectangle.GetHeight() + GetBorderThickness();
            else
                left = mRectangle.GetLeft() + GetBorderThickness() + kBoxSize;
            mTextLabel = new UITextLabel(text, font, GetId(),
                                         GERectangle(left, mRectangle.GetTop() + GetBorderThickness(),
                                                     mRectangle.GetRight() - GetBorderThickness(),
                                                     mRectangle.GetTop() + (mRectangle.GetHeight() - GetBorderThickness() * 2)),
                                         GetForm(), kLabelSingleLine, GetIndex(), 0);
        }
        mHasText = true;
        SetDirty(true);
    } else {
        mHasText = false;
    }
}

void UICheckBox::ToggleCheck()
{
    if (!mIsDisabled)
        SetChecked(!mIsChecked);
}

void UICheckBox::ButtonDown()
{
    if (!mIsDisabled)
        UIButton::ButtonDown();
}

S32 UICheckBox::MouseLButtonDown()
{
    if (!mIsDisabled)
        return UIButton::MouseLButtonDown();
    return keseOK;
}

S32 UICheckBox::MouseLButtonUp()
{
    if (!mIsDisabled)
        return UIButton::MouseLButtonUp();
    return keseOK;
}

S32 UICheckBox::MouseMove(const GE2DPoint &location)
{
    if (!mIsDisabled)
        return UIButton::MouseMove(location);
    return keseOK;
}

void UICheckBox::MouseOver()
{
    UIButton::MouseOver();
}
