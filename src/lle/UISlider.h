// UISlider: a thumb to drag along a range of whole numbers (lle's exports).
#ifndef LLE_UISLIDER_H
#define LLE_UISLIDER_H

#include "GEBitmap.h"
#include "UIControl.h"

// the names are ours
enum {
    kSliderHorizontal = 0,
    kSliderVertical = 1,

    kTriggerRangeChanged = 0x3e8            // the database's number
};

class LLE_API UISlider : public UIControl {
public:
    // the thumb is as long as the slider is wide
    UISlider(U32 id, const GERectangle &rectangle, U32 style, UIForm *form, U32 index, U32 borderThickness);
    virtual ~UISlider() { mThumbBitmap->Dereference(); }

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual bool GetTabable() const { return false; }

protected:
    friend class UIScrollBar;

    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }

public:
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

protected:
    virtual void ButtonDown() {}
    virtual void ButtonUp();                    // beside the thumb: a page back or forth
    virtual void ChangeRange(U32 value);

public:
    S32 GetCurrentPoint(const GE2DPoint &location) const
    {
        return UMFloor(mStyle == kSliderVertical ? location.GetY() : location.GetX());
    }
    S32 GetCurrentRangeValue() const { return mCurrentRangeValue; }
    bool GetIsDragging() const { return mIsDragging; }
    void GetLocFromRange(S32 value, GE2DPoint &location) const;     // the thumb's
    S32 GetMaxRange() const { return mMaxRange; }
    S32 GetMinRange() const { return mMinRange; }
    U32 GetPageSize() const { return mPageSize; }
    U32 GetRange() const { return mRange; }
    U32 GetRangeFromLoc(const GE2DPoint &location) const;
    U32 GetSliderStyle() const { return mStyle; }
    const GERectangle &GetThumbRectangle() const { return mThumbRectangle; }
    void SetCurrentPoint(S32 point, GE2DPoint &location) const
    {
        if (mStyle == kSliderVertical)
            location.SetY(point);
        else
            location.SetX(point);
    }
    void SetCurrentRangeValue(S32 value);
    void SetPageSize(U32 size) { mPageSize = size; }
    void SetRange(U32 min, U32 max);

protected:
    void DecrementByPageSize();
    void IncrementByPageSize();
    void SetIsDragging(bool isDragging) { mIsDragging = isDragging; }

    GERectangle mThumbRectangle;
    GERectangle mCopiedThumbRectangle;
    GEBitmap *mThumbBitmap;
    U32 mStyle;
    float mPointsPerRange;
    float mRangePerPoint;
    S32 mCurrentRangeValue;
    S32 mPageSize;
    U32 mRange;
    S32 mMinRange;
    S32 mMaxRange;
    S32 mFirstPoint;                            // pixels on the screen, across or down
    S32 mEndPoint;                              // the first after it
    S32 mLastPoint;                             // the last that the thumb can start at
    S32 mDragOffset;                            // where on the thumb it's held
    bool mIsDragging;
};

ASSERT_SIZE(UISlider, 0xf8);

#endif
