#include "UIButton.h"

#include "ErrorSystem.h"
#include "GERasterizer.h"
#include "ISEntity.h"
#include "SESoundManager.h"
#include "UIForm.h"

UIButton::UIButton(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GERectangle &rectangle,
                   UIForm *form, U32 index, U32 borderThickness)
    : UIControl(kControlButton, id, rectangle, form, index, borderThickness)
{
    mButtonDownSound = -1;
    mButtonUpSound = -1;
    mIsMouseDown = false;
    mCopiedHasText = false;
    mText = 0;
    mCopiedText = 0;
    mState = kButtonNormal;
    mCopiedBitmap = 0;
    mBorderType = kBorderRaised;
    mIsKeyDown = false;
    mFocusedTextColor = GEColor(1.0f, 1.0f, 0.0f);

    mNormalBitmap = normal;
    if (mNormalBitmap != 0)
        mNormalBitmap->Reference();
    if (pressed != 0) {
        mPressedBitmap = pressed;
        mPressedBitmap->Reference();
    } else {
        mPressedBitmap = mNormalBitmap;
        if (mPressedBitmap != 0)
            mPressedBitmap->Reference();
    }
    mFocusedBitmap = focused;
    if (mFocusedBitmap != 0)
        mFocusedBitmap->Reference();

    mTextRectangle.SetLeft(mRectangle.GetLeft() + borderThickness);
    mTextRectangle.SetTop(mRectangle.GetTop() + borderThickness);
    mTextRectangle.SetRight(mRectangle.GetRight() - borderThickness);
    mTextRectangle.SetBottom(mRectangle.GetBottom() - borderThickness);
}

UIButton::~UIButton()
{
    if (mText != 0) {
        delete mText;
        delete mCopiedText;
    }
    if (mNormalBitmap != 0)
        mNormalBitmap->Dereference();
    if (mPressedBitmap != 0)
        mPressedBitmap->Dereference();
    if (mFocusedBitmap != 0)
        mFocusedBitmap->Dereference();
    if (mCopiedBitmap != 0)
        mCopiedBitmap->Dereference();
    if (mButtonDownSound != -1)
        GetSoundManager()->Unload(mButtonDownSound);
    if (mButtonUpSound != -1)
        GetSoundManager()->Unload(mButtonUpSound);
}

void UIButton::ButtonDown()
{
    if (mForm->GetTabStop() != mIndex && GetTabable())
        mForm->SetTabStop(mIndex);
    if (mState != kButtonPressed) {
        mBorderType = kBorderSunken;
        mState = kButtonPressed;
        SetDirty(true);
    }
    if (mButtonDownSound != -1)
        GetSoundManager()->Play(mButtonDownSound, 1.0f, 0.0f, 1.0f, false, 0);
}

void UIButton::ButtonUp()
{
    if (mForm->GetTabbingOn() && mForm->GetTabStop() == mIndex) {
        if (mState != kButtonFocused) {
            mState = kButtonFocused;
            SetDirty(true);
        }
    } else {
        if (mState != kButtonNormal) {
            mState = kButtonNormal;
            SetDirty(true);
        }
    }
    mBorderType = kBorderRaised;
    if (mButtonUpSound != -1)               // docs/BUGS.md: but the other one is played
#ifdef PORT
        GetSoundManager()->Play(mButtonUpSound, 1.0f, 0.0f, 1.0f, false, 0);
#else
        GetSoundManager()->Play(mButtonDownSound, 1.0f, 0.0f, 1.0f, false, 0);
#endif
}

void UIButton::ChangeFont(GEFont *font)
{
    if (mText != 0) {
        mText->SetFont(font);
        mCopiedText->SetFont(font);
    }
}

S32 UIButton::CopyData()
{
    S32 result = UIControl::CopyData();

    if (mCopiedBitmap != 0)
        mCopiedBitmap->Dereference();
    switch (mState) {
    case kButtonPressed:
        mCopiedBitmap = mPressedBitmap;
        break;
    case kButtonFocused:
        if (mFocusedBitmap != 0) {
            mCopiedBitmap = mFocusedBitmap;
            break;
        }
    case kButtonNormal:
        mCopiedBitmap = mNormalBitmap;
        break;
    }
    if (mCopiedBitmap != 0)
        mCopiedBitmap->Reference();
    mCopiedBitmapLocation.SetX(mBitmapDrawOffset.GetX() + mRectangle.GetLeft() + mBorderThickness);
    mCopiedBitmapLocation.SetY(mBitmapDrawOffset.GetY() + mRectangle.GetTop() + mBorderThickness);

    if (mText != 0 && mText->GetText().GetLength() > 0) {
        mCopiedTextRectangle = mTextRectangle;
        if (mState == kButtonPressed) {
            GE2DPoint point = mCopiedTextRectangle.GetTopLeft();
            mCopiedTextRectangle.SetTopLeft(GE2DPoint(point.GetX() + 1.0f, point.GetY() + 1.0f));
            point = mCopiedTextRectangle.GetBottomRight();
            mCopiedTextRectangle.SetBottomRight(GE2DPoint(point.GetX() + 1.0f, point.GetY() + 1.0f));
        }
        if (mText->GetTextExtent().GetWidth() < mCopiedTextRectangle.GetWidth())
            mCopiedTextRectangle.SetLeft(mCopiedTextRectangle.GetWidth() * 0.5f + mCopiedTextRectangle.GetLeft()
                                         - mText->GetTextExtent().GetWidth() * 0.5f);
        if (mText->GetTextExtent().GetHeight() < mCopiedTextRectangle.GetHeight())
            mCopiedTextRectangle.SetTop(mCopiedTextRectangle.GetHeight() * 0.5f + mCopiedTextRectangle.GetTop()
                                        - mText->GetTextExtent().GetHeight() * 0.5f);
        *mCopiedText = *mText;
        if (mState == kButtonFocused || mState == kButtonPressed)
            mCopiedText->SetFgColor(mFocusedTextColor);
        mCopiedHasText = true;
    } else {
        mCopiedHasText = false;
    }
    return result;
}

S32 UIButton::DrawPolygons()
{
    S32 result = UIControl::DrawPolygons();

    if (mCopiedBitmap != 0) {
        mCopiedBitmap->SetLocation(mCopiedBitmapLocation);
        result = GetRasterizer()->Draw(mCopiedBitmap, GetScreenIndex());
    }
    return result;
}

S32 UIButton::DrawText()
{
    mDrawCount--;

    S32 result = keseOK;
    if (mCopiedHasText) {
        mCopiedText->SetLocation(mCopiedTextRectangle.GetTopLeft());
        result = GetForm()->DrawClippedText(mCopiedTextRectangle, mCopiedText, this);
    }
    return result;
}

S32 UIButton::MouseLButtonDown()
{
    mIsMouseDown = true;
    CaptureMouse();
    ButtonDown();
    FireTriggerEvent(kTriggerButtonDown);
    return keseOK;
}

S32 UIButton::MouseLButtonUp()
{
    MouseMove(GetMouseLocation());
    mIsMouseDown = false;
    mIsKeyDown = false;
    ReleaseCapturedMouse();
    ReleaseCapturedKeyboard();
    if (mRectangle.Contains(GetMouseLocation())) {
        ButtonUp();
        FireTriggerEvent(kTriggerButtonUp);
    }
    return keseOK;
}

S32 UIButton::MouseMove(const GE2DPoint &location)
{
    if (mIsMouseDown || (GetHasMouseCapture() && GetRightMouseButtonDown())) {
        if (!mRectangle.Contains(location) && !mIsKeyDown) {
            if (mForm->GetTabbingOn() && mForm->GetTabStop() == mIndex) {
                if (mState != kButtonFocused) {
                    mState = kButtonFocused;
                    SetDirty(true);
                }
            } else {
                if (mState != kButtonNormal) {
                    mState = kButtonNormal;
                    SetDirty(true);
                }
            }
            mBorderType = kBorderRaised;
        } else {
            MouseOver();
        }
    }
    return keseOK;
}

void UIButton::MouseOver()
{
    if (mState != kButtonPressed) {
        mBorderType = kBorderSunken;
        mState = kButtonPressed;
        SetDirty(true);
    }
}

void UIButton::SetButtonDownSound(const UString &name)
{
    if (mButtonDownSound != -1)
        GetSoundManager()->Unload(mButtonDownSound);
    mButtonDownSound = GetSoundManager()->Load(name, 0, 1);
}

void UIButton::SetButtonUpSound(const UString &name)
{
    if (mButtonUpSound != -1)
        GetSoundManager()->Unload(mButtonUpSound);
    mButtonUpSound = GetSoundManager()->Load(name, 0, 1);
}

void UIButton::SetLocation(const GE2DPoint &location)
{
    UIControl::SetLocation(location);
    mTextRectangle.SetLeft(mRectangle.GetLeft() + GetBorderThickness());
    mTextRectangle.SetTop(mRectangle.GetTop() + GetBorderThickness());
    mTextRectangle.SetRight(mRectangle.GetRight() - GetBorderThickness());
    mTextRectangle.SetBottom(mRectangle.GetBottom() - GetBorderThickness());
}

void UIButton::SetText(const UWideString &text, GEFont *font)
{
    if (mText == 0) {
        mText = new GEText(font);
        mCopiedText = new GEText(font);
    }
    mText->SetText(text);
    SetDirty(true);
}

void UIButton::TabbedTo()
{
    mState = kButtonFocused;
    SetDirty(true);
}

void UIButton::TabbedFrom()
{
    mState = kButtonNormal;
    ReleaseCapturedMouse();
    ReleaseCapturedKeyboard();
    mIsMouseDown = false;
    mIsKeyDown = false;
    SetDirty(true);
}

S32 UIButton::UpdateKeyboard()
{
    if (sSpaceKey->JustPressed() || sEnterKey->JustPressed()) {
        mIsKeyDown = true;
        CaptureKeyboard();
        ButtonDown();
        if (!mIsMouseDown)
            FireTriggerEvent(kTriggerButtonDown);
    } else if ((mIsKeyDown && sSpaceKey->JustUnpressed()) || sEnterKey->JustUnpressed()) {
        mIsMouseDown = false;
        ReleaseCapturedMouse();
        ReleaseCapturedKeyboard();
        mIsKeyDown = false;
        ButtonUp();
        FireTriggerEvent(kTriggerButtonUp);
    }
    return keseOK;
}

#ifdef PORT
void UIButton::StretchPictures(float x, float y)
{
    if (mNormalBitmap != 0)
        mNormalBitmap->Stretch(x, y);
    if (mPressedBitmap != 0 && mPressedBitmap != mNormalBitmap)
        mPressedBitmap->Stretch(x, y);
    if (mFocusedBitmap != 0 && mFocusedBitmap != mNormalBitmap && mFocusedBitmap != mPressedBitmap)
        mFocusedBitmap->Stretch(x, y);
}
#endif
