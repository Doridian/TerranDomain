#include "UISlider.h"

#include "ErrorSystem.h"
#include "GERasterizer.h"
#include "UIForm.h"
#include "UIManager.h"
#include "UMath.h"

enum {
    kThumbBitmapSize = 20
};

UISlider::UISlider(U32 id, const GERectangle &rectangle, U32 style, UIForm *form, U32 index, U32 borderThickness)
    : UIControl(kControlSlider, id, rectangle, form, index, borderThickness)
{
    float thumbSize;

    mStyle = style;
    mIsDragging = false;
    mCurrentRangeValue = 0;
    mDragOffset = 0;
#ifdef PORT
    mMinRange = 1;              // the original leaves both unset, and SetRange compares them
    mMaxRange = 0;
#endif
    mBorderType = kBorderSunken;
    if (mStyle == kSliderHorizontal) {
        thumbSize = rectangle.GetHeight();
        mFirstPoint = UMFloor(rectangle.GetLeft());
        mEndPoint = UMFloor(rectangle.GetRight());
    } else {
        thumbSize = rectangle.GetWidth();
        mFirstPoint = UMFloor(rectangle.GetTop());
        mEndPoint = UMFloor(mRectangle.GetBottom()) + 1;
    }
    mLastPoint = UMFloor(mEndPoint - thumbSize);
    mThumbRectangle = GERectangle(mRectangle.GetLeft(), mRectangle.GetTop(), (mRectangle.GetLeft() + thumbSize),
                                  (mRectangle.GetTop() + thumbSize));
    mThumbBitmap = form->GetManager()->CreateBitmapForScaledControl(form->GetManager()->GetDragBarBitmap(),
                                                                   mThumbRectangle);
    SetRange(0, 0);
    mPageSize = 0;
}

void UISlider::ButtonUp()
{
    if (mIsDragging) {
        mIsDragging = false;
    } else if (mRectangle.Contains(GetMouseLocation())) {
        KEPT mouse;
        if (mStyle == kSliderVertical) {
            mouse = GetMouseLocation().GetY();
            if (mouse < mThumbRectangle.GetTop())
                DecrementByPageSize();
            else
                IncrementByPageSize();
        } else {
            mouse = GetMouseLocation().GetX();
            if (mouse < mThumbRectangle.GetLeft())
                DecrementByPageSize();
            else
                IncrementByPageSize();
        }
    }
}

void UISlider::ChangeRange(U32 value)
{
    mCurrentRangeValue = value;
    FireTriggerEvent(kTriggerRangeChanged);
}

S32 UISlider::CopyData()
{
    S32 result = UIControl::CopyData();
    mCopiedThumbRectangle = mThumbRectangle;
    return result;
}

void UISlider::DecrementByPageSize()
{
    S32 value = mCurrentRangeValue - mPageSize;
    if (value <= mMinRange)
        SetCurrentRangeValue(mMinRange);
    else
        SetCurrentRangeValue(value);
}

S32 UISlider::DrawPolygons()
{
    UIControl::DrawPolygons();
    mThumbBitmap->SetLocation(mCopiedThumbRectangle.GetTopLeft());
    return GetRasterizer()->Draw(mThumbBitmap, GetScreenIndex());
}

void UISlider::GetLocFromRange(S32 value, GE2DPoint &location) const
{
    S32 point = UMFloor((value - mMinRange) * mPointsPerRange + mFirstPoint);
    SetCurrentPoint(point, location);
    if (mStyle == kSliderHorizontal)
        location.SetY(mRectangle.GetTop());
    else
        location.SetX(mRectangle.GetLeft());
}

U32 UISlider::GetRangeFromLoc(const GE2DPoint &location) const
{
    S32 point = GetCurrentPoint(location);
    float value;
    if (point == mLastPoint)
        value = (KEPT)mMaxRange;
    else if (point == mFirstPoint)
        value = (KEPT)mMinRange;
    else
        value = (point - mFirstPoint) * mRangePerPoint + mMinRange;
    return UMFloor(value);
}

void UISlider::IncrementByPageSize()
{
    if (mCurrentRangeValue + mPageSize >= mMaxRange)
        SetCurrentRangeValue(mMaxRange);
    else
        SetCurrentRangeValue(mCurrentRangeValue + mPageSize);
}

S32 UISlider::MouseLButtonDown()
{
    CaptureMouse();
    if (mThumbRectangle.Contains(GetMouseLocation())) {
        mIsDragging = true;

        S32 point = GetCurrentPoint(GetMouseLocation());
        mDragOffset = point - GetCurrentPoint(mThumbRectangle.GetTopLeft());
    }
    ButtonDown();
    return keseOK;
}

S32 UISlider::MouseLButtonUp()
{
    ReleaseCapturedMouse();
    ButtonUp();
    return keseOK;
}

S32 UISlider::MouseMove(const GE2DPoint &location)
{
    GE2DPoint thumb = mThumbRectangle.GetTopLeft();
    S32 point = GetCurrentPoint(location) - mDragOffset;
    if (mIsDragging && mLastPoint >= mFirstPoint) {
        if (point < mFirstPoint)
            point = mFirstPoint;
        else if (point > mLastPoint)
            point = mLastPoint;
        SetCurrentPoint(point, thumb);
        mThumbRectangle = GERectangle(thumb.GetX(), thumb.GetY(), mThumbRectangle.GetWidth() + thumb.GetX(),
                                      mThumbRectangle.GetHeight() + thumb.GetY());
        ChangeRange(GetRangeFromLoc(mThumbRectangle.GetTopLeft()));
        SetDirty(true);
    }
    return keseOK;
}

void UISlider::SetCurrentRangeValue(S32 value)
{
    GE2DPoint thumb = mThumbRectangle.GetTopLeft();

    if (value < mMinRange)
        value = mMinRange;
    else if (value > mMaxRange)
        value = mMaxRange;
    if (mCurrentRangeValue != value) {
        SetDirty(true);
        ChangeRange(value);
        if (mCurrentRangeValue == mMinRange)
            SetCurrentPoint(mFirstPoint, thumb);
        else if (mCurrentRangeValue == mMaxRange)
            SetCurrentPoint(mLastPoint, thumb);
        else
            GetLocFromRange(mCurrentRangeValue, thumb);
        mThumbRectangle = GERectangle(thumb.GetX(), thumb.GetY(), mThumbRectangle.GetWidth() + thumb.GetX(),
                                      mThumbRectangle.GetHeight() + thumb.GetY());
    }
}

void UISlider::SetLocation(const GE2DPoint &location)
{
    GE2DPoint thumb;
    float thumbSize;

    UIControl::SetLocation(location);
    if (mStyle == kSliderHorizontal) {
        thumbSize = mRectangle.GetHeight();
        mFirstPoint = UMFloor(location.GetX());
        mEndPoint = UMFloor(mRectangle.GetRight()) + 1;
    } else {
        thumbSize = mRectangle.GetWidth();
        mFirstPoint = UMFloor(location.GetY());
        mEndPoint = UMFloor(mRectangle.GetBottom()) + 1;
    }
    mLastPoint = UMFloor(mEndPoint - thumbSize);

    S32 points = mLastPoint - mFirstPoint;
    S32 range = mRange;
    if (range != 0) {
        mPointsPerRange = (KEPT)points / (KEPT)range;
        mRangePerPoint = (KEPT)range / (KEPT)points;
    } else {
        mPointsPerRange = 0.0f;
        mRangePerPoint = 0.0f;
    }
    GetLocFromRange(mCurrentRangeValue, thumb);
    mThumbRectangle = GERectangle(thumb.GetX(), thumb.GetY(), (thumb.GetX() + thumbSize),
                                  (thumb.GetY() + thumbSize));

    GEBitmap *bitmap = mForm->GetManager()->GetDragBarBitmap();
    mThumbBitmap->SetXYScale(bitmap->GetXScale() * thumbSize / kThumbBitmapSize,
                             bitmap->GetYScale() * thumbSize / kThumbBitmapSize);
}

void UISlider::SetRange(U32 min, U32 max)
{
    if (min != mMinRange || max != mMaxRange) {
        S32 points = mLastPoint - mFirstPoint;
        mMinRange = min;
        mMaxRange = max;

        S32 range = max - min;
        mRange = range;
        if (range != 0) {
            mPointsPerRange = (KEPT)points / (KEPT)range;
            mRangePerPoint = (KEPT)range / (KEPT)points;
        } else {
            mPointsPerRange = 0.0f;
            mRangePerPoint = 0.0f;
        }
        if (mCurrentRangeValue < (S32)min)
            SetCurrentRangeValue(min);
        else if (mCurrentRangeValue > (S32)max)
            SetCurrentRangeValue(max);
    }
}
