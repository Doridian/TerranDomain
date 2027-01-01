#include "UIScrollBar.h"

#include "ErrorSystem.h"
#include "UIForm.h"
#include "UIManager.h"
#ifdef PORT
#include "../common/Look.h"
#endif

#ifdef PORT
#define kScrollBarWidth ((int)LookGetTextSize(20))
#else
enum {
    kScrollBarWidth = 20
};
#endif

// docs/BUGS.md: the conditions of the rectangle's size have the location in
// them, so that a horizontal one is as high as it's long
UIScrollBar::UIScrollBar(U32 id, const GE2DPoint &location, float length, U32 style, UIForm *form, U32 index,
                         U32 borderThickness)
    : UIControl(kControlScrollBar, id,
                GERectangle(location,
                            location.GetX() + (style == kSliderVertical) ? kScrollBarWidth - 1 : length - 1,
                            location.GetY() + (style == kSliderVertical) ? length - 1 : kScrollBarWidth - 1),
                form, index, 0)
{
    GERectangle sliderRectangle;
    GE2DPoint sliderLocation;
    GE2DPoint incrementLocation;
    GEBitmap *decrementNormal;
    GEBitmap *decrementPressed;
    GEBitmap *incrementNormal;
    GEBitmap *incrementPressed;

    sliderLocation = location;
    incrementLocation = location;
    mIsSliderHeld = false;
    mIsDecrementHeld = false;
    mIsIncrementHeld = false;
    if (style == kSliderVertical) {
        sliderLocation.SetY(location.GetY() + kScrollBarWidth);
        incrementLocation.SetY(location.GetY() + length - kScrollBarWidth);
        incrementNormal = mForm->GetManager()->GetSBBitmapDownNormal();
        incrementPressed = mForm->GetManager()->GetSBBitmapDownPressed();
        decrementNormal = mForm->GetManager()->GetSBBitmapUpNormal();
        decrementPressed = mForm->GetManager()->GetSBBitmapUpPressed();
    } else {
        sliderLocation = GE2DPoint(location.GetX() + kScrollBarWidth, location.GetY());
        incrementLocation.SetX(location.GetX() + length - kScrollBarWidth);
        incrementNormal = mForm->GetManager()->GetSBBitmapRightNormal();
        incrementPressed = mForm->GetManager()->GetSBBitmapRightPressed();
        decrementNormal = mForm->GetManager()->GetSBBitmapLeftNormal();
        decrementPressed = mForm->GetManager()->GetSBBitmapLeftPressed();
    }
    sliderRectangle.SetTopLeft(sliderLocation);
    sliderRectangle.SetRight((style == kSliderVertical ? kScrollBarWidth : length - 2 * kScrollBarWidth)
                             + sliderLocation.GetX());
    sliderRectangle.SetBottom((style == kSliderVertical ? length - 2 * kScrollBarWidth : kScrollBarWidth)
                              + sliderLocation.GetY());
    mSlider = new UISlider(GetId(), sliderRectangle, style, form, GetIndex(), borderThickness);
#ifdef PORT
    // the arrows are as large as the bar is wide
    GERectangle button(location, (float)kScrollBarWidth, (float)kScrollBarWidth);
    decrementNormal = mForm->GetManager()->CreateBitmapForScaledControl(decrementNormal, button);
    decrementPressed = mForm->GetManager()->CreateBitmapForScaledControl(decrementPressed, button);
    incrementNormal = mForm->GetManager()->CreateBitmapForScaledControl(incrementNormal, button);
    incrementPressed = mForm->GetManager()->CreateBitmapForScaledControl(incrementPressed, button);
#endif
    mDecrementButton = new UIScrollButton(GetId(), decrementNormal, decrementPressed, location, form, mSlider, 1,
                                          GetIndex());
    mIncrementButton = new UIScrollButton(GetId(), incrementNormal, incrementPressed, incrementLocation, form,
                                          mSlider, 0, GetIndex());
#ifdef PORT
    decrementNormal->Dereference();
    decrementPressed->Dereference();
    incrementNormal->Dereference();
    incrementPressed->Dereference();
#endif
}

UIScrollBar::~UIScrollBar()
{
    delete mSlider;
    delete mIncrementButton;
    delete mDecrementButton;
}

S32 UIScrollBar::CopyData()
{
    UIControl::CopyData();
    mIncrementButton->CopyData();
    mDecrementButton->CopyData();
    return mSlider->CopyData();
}

S32 UIScrollBar::DrawPolygons()
{
    UIControl::DrawPolygons();
    mSlider->DrawPolygons();
    mIncrementButton->DrawPolygons();
    return mDecrementButton->DrawPolygons();
}

S32 UIScrollBar::DrawText()
{
    mDecrementButton->DrawText();
    mIncrementButton->DrawText();
    mSlider->DrawText();
    mDrawCount--;
    return keseOK;
}

void UIScrollBar::IncrementBy(S32 amount)
{
    if (mSlider != 0)
        mSlider->SetCurrentRangeValue(mSlider->GetCurrentRangeValue() + amount);
}

S32 UIScrollBar::MouseLButtonDown()
{
    S32 result;
    if (mDecrementButton->GetRectangle().Contains(GetMouseLocation())) {
        result = mDecrementButton->MouseLButtonDown();
        mIsDecrementHeld = true;
    } else if (mIncrementButton->GetRectangle().Contains(GetMouseLocation())) {
        result = mIncrementButton->MouseLButtonDown();
        mIsIncrementHeld = true;
    } else {
        result = mSlider->MouseLButtonDown();
        mIsSliderHeld = true;
    }
    CaptureMouse();
    return result;
}

S32 UIScrollBar::MouseLButtonUp()
{
    S32 result = keseOK;
    if (mIsSliderHeld)
        result = mSlider->MouseLButtonUp();
    if (mIsIncrementHeld)
        result = mIncrementButton->MouseLButtonUp();
    if (mIsDecrementHeld)
        result = mDecrementButton->MouseLButtonUp();
    mIsSliderHeld = false;
    mIsIncrementHeld = false;
    mIsDecrementHeld = false;
    ReleaseCapturedMouse();
    return result;
}

S32 UIScrollBar::MouseMove(const GE2DPoint &location)
{
    S32 result = keseOK;
    if (mIsSliderHeld || mSlider->GetRectangle().Contains(GetMouseLocation()))
        result = mSlider->MouseMove(location);
    if (mIsIncrementHeld && mIncrementButton->GetRectangle().Contains(GetMouseLocation()))
        mIncrementButton->ButtonDown();
    if (mIsDecrementHeld && mDecrementButton->GetRectangle().Contains(GetMouseLocation()))
        mDecrementButton->ButtonDown();
    return result;
}

void UIScrollBar::SetLocation(const GE2DPoint &location)
{
    UIControl::SetLocation(location);
    if (mSlider->GetSliderStyle() == kSliderVertical) {
        mIncrementButton->SetLocation(GE2DPoint(location.GetX(), mRectangle.GetBottom() - kScrollBarWidth));
        mSlider->SetRectangle(
            GERectangle(GE2DPoint(location.GetX(), location.GetY() + kScrollBarWidth),
                        GE2DPoint(location.GetX() + kScrollBarWidth - 1.0f,
                                  mRectangle.GetBottom() - kScrollBarWidth - 1.0f)));
    } else {
        mIncrementButton->SetLocation(GE2DPoint(mRectangle.GetRight() - kScrollBarWidth, location.GetY()));
        mSlider->SetRectangle(
            GERectangle(GE2DPoint(location.GetX() + kScrollBarWidth, location.GetY()),
                        GE2DPoint(mRectangle.GetRight() - kScrollBarWidth - 1.0f,
                                  location.GetY() + kScrollBarWidth - 1.0f)));
    }
    mDecrementButton->SetLocation(location);
}
