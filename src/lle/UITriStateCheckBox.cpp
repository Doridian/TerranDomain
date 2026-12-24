#include "UITriStateCheckBox.h"

#include "ErrorSystem.h"
#include "GEBitmap.h"
#include "UIForm.h"
#include "UIManager.h"

// the box and its picture, in pixels
enum {
    kBoxSize = 20
};

void UITriStateCheckBox::ChangeWidth(U32 width)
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

UITriStateCheckBox::UITriStateCheckBox(U32 id, const UWideString &text, GEFont *font, const GERectangle &rectangle,
                                       UIForm *form, U32 index, U32 borderThickness)
    : UIButton(id, form->GetManager()->GetCheckOff(), 0, form->GetManager()->GetCheckDownOff(),
               GERectangle(rectangle.GetTopLeft(),
                           GE2DPoint(rectangle.GetWidth() > kBoxSize ? rectangle.GetRight()
                                                                     : rectangle.GetLeft() + (kBoxSize - 1),
                                     rectangle.GetHeight() > kBoxSize ? rectangle.GetBottom()
                                                                      : rectangle.GetTop() + (kBoxSize - 1))),
               form, index, borderThickness)
{
    mCheckState = kCheckOff;
    mTextLabel = 0;
    mHasText = false;

    float height = rectangle.GetHeight();
    if (height > kBoxSize)
        SetBitmapDrawOffset(GE2DPoint(0.0f, (height - (float)borderThickness * 2.0f) * 0.5f - kBoxSize / 2));
    SetText(text, font);
}

S32 UITriStateCheckBox::CopyData()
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

S32 UITriStateCheckBox::DrawPolygons()
{
    S32 result = UIButton::DrawPolygons();
    if (mTextLabel != 0)
        result = mTextLabel->DrawPolygons();
    return result;
}

S32 UITriStateCheckBox::DrawText()
{
    mDrawCount--;

    S32 result = keseOK;
    if (mTextLabel != 0)
        result = mTextLabel->DrawText();
    return result;
}

void UITriStateCheckBox::SetCheckState(U32 state)
{
    mCheckState = state;
    switch (state) {
    case kCheckOff:
        SetNormalBitmap(mForm->GetManager()->GetCheckOff());
        SetPressedBitmap(mForm->GetManager()->GetCheckDownOff());
        FireTriggerEvent(kTriggerChecked);
        break;
    case kCheckOn:
        SetNormalBitmap(mForm->GetManager()->GetCheckOn());
        SetPressedBitmap(mForm->GetManager()->GetCheckDownOn());
        FireTriggerEvent(kTriggerChecked);
        break;
    case kCheckNot:
        SetNormalBitmap(mForm->GetManager()->GetCheckNot());
        SetPressedBitmap(mForm->GetManager()->GetCheckDownNot());
        FireTriggerEvent(kTriggerChecked);
        break;
    }
}

void UITriStateCheckBox::SetLocation(const GE2DPoint &location)
{
    GE2DPoint textLocation;

    UIControl::SetLocation(location);
    if (mTextLabel != 0) {
        textLocation.SetX(mRectangle.GetLeft() + GetBorderThickness() + kBoxSize);
        textLocation.SetY(mRectangle.GetTop() + GetBorderThickness());
        mTextLabel->SetLocation(textLocation);
    }
}

void UITriStateCheckBox::SetText(const UWideString &text, GEFont *font)
{
    if (text.GetLength() > 0) {
        if (mTextLabel != 0) {
            mTextLabel->SetText(text);
            SetDirty(true);
        } else {
            mTextLabel = new UITextLabel(text, font, GetId(),
                                         GERectangle(mRectangle.GetLeft() + GetBorderThickness() + kBoxSize,
                                                     mRectangle.GetTop() + GetBorderThickness(),
                                                     mRectangle.GetRight() - GetBorderThickness(),
                                                     mRectangle.GetBottom() - GetBorderThickness()),
                                         GetForm(), kLabelSingleLine, GetIndex(), 0);
        }
        mHasText = true;
        SetDirty(true);
    } else {
        mHasText = false;
    }
}

void UITriStateCheckBox::CycleCheck()
{
    mCheckState = (mCheckState + 1) % kCheckStateCount;
    SetCheckState(mCheckState);
}
