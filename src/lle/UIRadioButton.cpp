#include "UIRadioButton.h"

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

UIRadioButton::UIRadioButton(U32 id, const UWideString &text, GEFont *font, const GERectangle &rectangle, UIForm *form,
                             U32 index, U32 borderThickness, bool staysPressed, bool isChecked, bool scalesBitmap)
    : UIButton(id, form->GetManager()->GetRadioOff(), 0, form->GetManager()->GetRadioDownOff(),
               GERectangle(rectangle.GetTopLeft(),
                           GE2DPoint(!scalesBitmap && rectangle.GetWidth() <= kBoxSize
                                         ? rectangle.GetLeft() + (kBoxSize - 1) : rectangle.GetRight(),
                                     !scalesBitmap && rectangle.GetHeight() <= kBoxSize
                                         ? rectangle.GetTop() + (kBoxSize - 1) : rectangle.GetBottom())),
               form, index, borderThickness)
{
    mTextLabel = 0;
    mHasText = false;
    mStaysPressed = staysPressed;
    mIsChecked = isChecked;
    mScalesBitmap = scalesBitmap;
    mOtherNormalBitmap = mForm->GetManager()->GetRadioOn();
    mOtherNormalBitmap->Reference();
    mOtherPressedBitmap = mForm->GetManager()->GetRadioDownOn();
    mOtherPressedBitmap->Reference();
    if (mIsChecked) {
        GEBitmap *normal = mNormalBitmap;
        if (normal != 0)
            normal->Reference();
        GEBitmap *pressed = mPressedBitmap;
        if (pressed != 0)
            pressed->Reference();
        SetNormalBitmap(mOtherNormalBitmap);
        SetPressedBitmap(mOtherPressedBitmap);
        mOtherNormalBitmap->Dereference();
        mOtherNormalBitmap = normal;
        mOtherNormalBitmap->Reference();
        mOtherPressedBitmap->Dereference();
        mOtherPressedBitmap = pressed;
        mOtherPressedBitmap->Reference();
        if (normal != 0)
            normal->Dereference();
        if (pressed != 0)
            pressed->Dereference();
    }
    if (!mScalesBitmap) {
        KEPT height = rectangle.GetHeight();
        if (height > kBoxSize)
            SetBitmapDrawOffset(GE2DPoint(0.0f, (height - (KEPT)(borderThickness * 2)) * 0.5f - kBoxSize / 2));
    }
    SetText(text, font);
}

void UIRadioButton::Check()
{
    if (!mIsChecked) {
        RemoveOtherChecks();
        mIsChecked = true;
        GEBitmap *normal = mNormalBitmap;
        if (normal != 0)
            normal->Reference();
        GEBitmap *pressed = mPressedBitmap;
        if (pressed != 0)
            pressed->Reference();
        SetNormalBitmap(mOtherNormalBitmap);
        SetPressedBitmap(mOtherPressedBitmap);
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Dereference();
        mOtherNormalBitmap = normal;
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Reference();
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Dereference();
        mOtherPressedBitmap = pressed;
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Reference();
        SetDirty(true);
        if (normal != 0)
            normal->Dereference();
        if (pressed != 0)
            pressed->Dereference();
        mBorderType = kBorderSunken;
        if (mStaysPressed)
            mState = kButtonPressed;
        FireTriggerEvent(kTriggerChecked);
    }
}

S32 UIRadioButton::CopyData()
{
    if (mIsChecked && mStaysPressed)
        mBorderType = kBorderSunken;

    S32 result = UIButton::CopyData();
    if (mHasText) {
        result = mTextLabel->CopyData();
    } else if (mTextLabel != 0) {
        delete mTextLabel;
        mTextLabel = 0;
    }
    return result;
}

S32 UIRadioButton::DrawPolygons()
{
    S32 result;
    if (mScalesBitmap && mCopiedBitmap != 0) {
        float xScale = mCopiedBitmap->GetXScale();
        float yScale = mCopiedBitmap->GetYScale();
        mCopiedBitmap->SetXYScale((mCopiedDrawRectangle.GetHeight() / kBoxSize) * xScale,
                                  (mCopiedDrawRectangle.GetHeight() / kBoxSize) * yScale);
        result = UIButton::DrawPolygons();
        mCopiedBitmap->SetXYScale(xScale, yScale);
    } else {
        result = UIButton::DrawPolygons();
    }
    if (mTextLabel != 0)
        result = mTextLabel->DrawPolygons();
    return result;
}

S32 UIRadioButton::DrawText()
{
    S32 result = UIButton::DrawText();
    if (mTextLabel != 0)
        result = mTextLabel->DrawText();
    return result;
}

S32 UIRadioButton::MouseLButtonDown()
{
    S32 result = keseOK;
    if (!mStaysPressed || !mIsChecked)
        result = UIButton::MouseLButtonDown();
    return result;
}

S32 UIRadioButton::MouseLButtonUp()
{
    return UIButton::MouseLButtonUp();
}

void UIRadioButton::RemoveOtherChecks()
{
    S32 i;
    for (i = mIndex - 1; i >= 0; i--) {
        UIControl *control = mForm->GetControl(i);
        if (control == 0 || control->GetType() != kControlRadioButton)
            break;
        if (((UIRadioButton *)control)->GetIsChecked()) {
            ((UIRadioButton *)control)->UnCheck();
            return;
        }
    }
    for (i = mIndex + 1; i < (S32)mForm->GetControlCount(); i++) {
        UIControl *control = mForm->GetControl(i);
        if (control == 0 || control->GetType() != kControlRadioButton)
            break;
        if (((UIRadioButton *)control)->GetIsChecked()) {
            ((UIRadioButton *)control)->UnCheck();
            return;
        }
    }
}

void UIRadioButton::SetDownCheckedBitmap(GEBitmap *bitmap)
{
    if (mIsChecked) {
        if (mPressedBitmap != 0)
            mPressedBitmap->Dereference();
        mPressedBitmap = bitmap;
        if (mPressedBitmap != 0)
            mPressedBitmap->Reference();
    } else {
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Dereference();
        mOtherPressedBitmap = bitmap;
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Reference();
    }
}

void UIRadioButton::SetDownUncheckedBitmap(GEBitmap *bitmap)
{
    if (mIsChecked) {
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Dereference();
        mOtherPressedBitmap = bitmap;
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Reference();
    } else {
        if (mPressedBitmap != 0)
            mPressedBitmap->Dereference();
        mPressedBitmap = bitmap;
        if (mPressedBitmap != 0)
            mPressedBitmap->Reference();
    }
}

#ifdef PORT
void UIRadioButton::ChangeFont(GEFont *font)
{
    if (!mScalesBitmap && LookGetTextSize(kBoxSize) != kBoxSize) {
        mScalesBitmap = true;
        SetBitmapDrawOffset(GE2DPoint(0.0f, 0.0f));
    }
    if (mTextLabel != 0) {
        float left = mRectangle.GetLeft() + GetBorderThickness() + (mScalesBitmap ? mRectangle.GetHeight() : kBoxSize);
        mTextLabel->SetRectangle(GERectangle(left, mRectangle.GetTop() + GetBorderThickness(),
                                             mRectangle.GetRight() - GetBorderThickness(),
                                             mRectangle.GetHeight() + mRectangle.GetTop() - GetBorderThickness()));
        mTextLabel->ChangeFont(font);
    }
}
#endif

void UIRadioButton::SetLocation(const GE2DPoint &location)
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

void UIRadioButton::SetText(const UWideString &text, GEFont *font)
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
                                                     mRectangle.GetWidth() + mRectangle.GetLeft() - GetBorderThickness(),
                                                     mRectangle.GetHeight() + mRectangle.GetTop() - GetBorderThickness()),
                                         GetForm(), kLabelSingleLine, GetIndex(), 0);
        }
        mHasText = true;
        SetDirty(true);
    } else {
        mHasText = false;
    }
}

void UIRadioButton::SetUpCheckedBitmap(GEBitmap *bitmap)
{
    if (mIsChecked) {
        if (mNormalBitmap != 0)
            mNormalBitmap->Dereference();
        mNormalBitmap = bitmap;
        if (mNormalBitmap != 0)
            mNormalBitmap->Reference();
    } else {
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Dereference();
        mOtherNormalBitmap = bitmap;
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Reference();
    }
}

void UIRadioButton::SetUpUncheckedBitmap(GEBitmap *bitmap)
{
    if (mIsChecked) {
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Dereference();
        mOtherNormalBitmap = bitmap;
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Reference();
    } else {
        if (mNormalBitmap != 0)
            mNormalBitmap->Dereference();
        mNormalBitmap = bitmap;
        if (mNormalBitmap != 0)
            mNormalBitmap->Reference();
    }
}

void UIRadioButton::UnCheck()
{
    if (mIsChecked) {
        mIsChecked = false;
        GEBitmap *normal = mNormalBitmap;
        if (normal != 0)
            normal->Reference();
        GEBitmap *pressed = mPressedBitmap;
        if (pressed != 0)
            pressed->Reference();
        SetNormalBitmap(mOtherNormalBitmap);
        SetPressedBitmap(mOtherPressedBitmap);
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Dereference();
        mOtherNormalBitmap = normal;
        if (mOtherNormalBitmap != 0)
            mOtherNormalBitmap->Reference();
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Dereference();
        mOtherPressedBitmap = pressed;
        if (mOtherPressedBitmap != 0)
            mOtherPressedBitmap->Reference();
        SetDirty(true);
        if (normal != 0)
            normal->Dereference();
        if (pressed != 0)
            pressed->Dereference();
        if (mStaysPressed)
            mState = kButtonNormal;
        mBorderType = kBorderRaised;
        FireTriggerEvent(kTriggerUnchecked);
    }
}
