#include "UIBlinkingButton.h"

#include "GERasterizer.h"
#include "UMath.h"

enum {
    kBlinkTimeDefault = 250,
    kBlinkTimeMin = 50,
    kBlinkTimeMax = 5000
};

UIBlinkingButton::UIBlinkingButton(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed,
                                   const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness,
                                   U32 blinkTime)
    : UIButton(id, normal, focused, pressed, rectangle, form, index, borderThickness),
      mTimer(kBlinkTimeDefault, kTimeMilliseconds, false)
{
    U32 time;
    if (blinkTime == 0)
        time = kBlinkTimeDefault;
    else
        time = blinkTime < kBlinkTimeMin ? kBlinkTimeMin : blinkTime > kBlinkTimeMax ? kBlinkTimeMax : blinkTime;
    mBlinkTime = time;
    mTimer.SetTimeDelay(time);
    mIsBlinking = false;
    mWasAlwaysDirty = mIsAlwaysDirty;
    mIsFadingOut = 1;
    mNeedsOpacities = true;
}

void UIBlinkingButton::SetIsBlinking(bool isBlinking)
{
    if (mIsBlinking != isBlinking) {
        mIsBlinking = isBlinking;
        mTimer.Stop();
        if (mIsBlinking) {
            mTimer.Start();
            mIsAlwaysDirty = true;
            SetDirty(true);
            SetDisplayMode(1);
        } else {
            mIsAlwaysDirty = mWasAlwaysDirty;
            SetDirty(true);
        }
    }
}

S32 UIBlinkingButton::CopyData()
{
    if (mNeedsOpacities) {
        mPressedBitmapOpacity = 1.0f;
        mNormalBitmapOpacity = 1.0f;
        mBgOpacity = GetBgOpacity();
        mOldBorderOpacity = GetBorderOpacity();
        mNeedsOpacities = false;
    }
    if (mTimer.Poll())
        mIsFadingOut = mIsFadingOut != 1;

    float left = (float)mTimer.GetTimeLeft() / mBlinkTime;
    if (mIsBlinking && mState != kButtonPressed) {
        float opacity;
        if (mIsFadingOut == 1)
            opacity = UMCos(kUMHalfPi - (1.0f - left) * kUMHalfPi);
        else
            opacity = UMCos(kUMHalfPi - left * kUMHalfPi);
        SetBgOpacity(opacity * mBgOpacity);
        SetBorderOpacity(opacity * mOldBorderOpacity);
        if (mPressedBitmap != 0)
            mPressedBitmap->SetOpacity(opacity * mPressedBitmapOpacity);
        if (mNormalBitmap != 0)
            mNormalBitmap->SetOpacity(opacity * mNormalBitmapOpacity);
    } else {
        SetBgOpacity(mBgOpacity);
        SetBorderOpacity(mOldBorderOpacity);
        if (mPressedBitmap != 0)
            mPressedBitmap->SetOpacity(mPressedBitmapOpacity);
        if (mNormalBitmap != 0)
            mNormalBitmap->SetOpacity(mNormalBitmapOpacity);
    }
    return UIButton::CopyData();
}

S32 UIBlinkingButton::DrawPolygons()
{
    S32 result = UIControl::DrawPolygons();

    if (mCopiedBitmap != 0) {
        mCopiedBitmap->SetLocation(mCopiedBitmapLocation);
        result = GetRasterizer()->Draw(mCopiedBitmap, GetScreenIndex());
    }
    return result;
}

S32 UIBlinkingButton::DrawText()
{
    return UIButton::DrawText();
}
