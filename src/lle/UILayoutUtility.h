// UILayoutUtility: where a form, a control or a background is in what contains
// it (lle's exports): each edge at a distance from one of the container's.
#ifndef LLE_UILAYOUTUTILITY_H
#define LLE_UILAYOUTUTILITY_H

#include "../common/StaticAssert.h"
#include "LLEApi.h"

class GERectangle;

// What an offset is from. The names are ours; left and top are the same, as
// are right and bottom.
enum {
    kLayoutFromLeft = 0,
    kLayoutAfterCenter = 1,         // to the right of the middle, or below it
    kLayoutBeforeCenter = 2,
    kLayoutFromRight = 3,
    kLayoutProportional = 4,        // 0 the left or top edge, 1 the right or bottom one
    kLayoutFromOpposite = 5         // from this one's own left or top: a width or height
};

class LLE_API UILayoutUtility {
public:
    UILayoutUtility();
    ~UILayoutUtility() {}

    // rounded to pixels. With exclusive coordinates, right and bottom are the
    // first pixels outside of it, and one is taken off
    void CalculateRectangle(const GERectangle &container, GERectangle &rectangle, bool useExclusiveCoords) const;
#ifdef PORT
    // Laid out for 4:3. In a wider picture nothing is stretched: it goes to the middle as a whole, or, for the game's own
    // form, each part to the side of the picture that it belongs to
    void CalculateRectangle(const GERectangle &container, GERectangle &rectangle, bool useExclusiveCoords,
                            bool isAtSides, bool isBackground) const;
#endif

    float GetBottomOffset() const { return mBottom; }
    U32 GetBottomOffsetType() const { return mBottomType; }
    float GetLeftOffset() const { return mLeft; }
    U32 GetLeftOffsetType() const { return mLeftType; }
    float GetRightOffset() const { return mRight; }
    U32 GetRightOffsetType() const { return mRightType; }
    float GetTopOffset() const { return mTop; }
    U32 GetTopOffsetType() const { return mTopType; }

    // by pixels to the right or down; the size is the container's
    void OffsetBottom(S32 offset, U32 size);
    void OffsetLeft(S32 offset, U32 size);
    void OffsetTop(S32 offset, U32 size);
    void OffsetRight(S32 offset, U32 size);

    void SetBottom(U32 type, float offset) { mBottom = offset; mBottomType = type; }
    void SetLeft(U32 type, float offset) { mLeft = offset; mLeftType = type; }
    void SetTop(U32 type, float offset) { mTop = offset; mTopType = type; }
    void SetRight(U32 type, float offset) { mRight = offset; mRightType = type; }

private:
    KEPT GetHorizontalPoint(const GERectangle &container, U32 type, float offset) const;
    KEPT GetVerticalPoint(const GERectangle &container, U32 type, float offset) const;

    float mLeft;
    float mRight;
    float mTop;
    float mBottom;
    U32 mLeftType;
    U32 mRightType;
    U32 mTopType;
    U32 mBottomType;
};

ASSERT_SIZE(UILayoutUtility, 0x20);

#endif
