#include "UILayoutUtility.h"

#include "GERectangle.h"

UILayoutUtility::UILayoutUtility()
{
    mLeft = 0.0f;
    mLeftType = kLayoutFromLeft;
    mRight = 0.0f;
    mRightType = kLayoutFromRight;
    mTop = 0.0f;
    mTopType = kLayoutFromLeft;
    mBottom = 0.0f;
    mBottomType = kLayoutFromRight;
}

void UILayoutUtility::CalculateRectangle(const GERectangle &container, GERectangle &rectangle,
                                         bool useExclusiveCoords) const
{
    rectangle.SetTop(GetVerticalPoint(container, mTopType, mTop));
    rectangle.SetLeft(GetHorizontalPoint(container, mLeftType, mLeft));
    rectangle.SetRight(GetHorizontalPoint(container, mRightType, mRight));
    rectangle.SetBottom(GetVerticalPoint(container, mBottomType, mBottom));
    rectangle.RoundToNearest();
    if (useExclusiveCoords == true) {
        rectangle.SetRight(rectangle.GetRight() - 1.0f);
        rectangle.SetBottom(rectangle.GetBottom() - 1.0f);
    }
}

KEPT UILayoutUtility::GetHorizontalPoint(const GERectangle &container, U32 type, float offset) const
{
    KEPT point = 0.0f;
    switch (type) {
    case kLayoutFromLeft:
        point = container.GetLeft() + offset;
        break;
    case kLayoutAfterCenter:
        point = container.GetLeft() + (container.GetWidth() * 0.5f + offset);
        break;
    case kLayoutBeforeCenter:
        point = container.GetLeft() + (container.GetWidth() * 0.5f - offset);
        break;
    case kLayoutFromRight:
        point = container.GetRight() - offset;
        break;
    case kLayoutProportional:
        point = container.GetLeft() + container.GetWidth() * offset;
        break;
    case kLayoutFromOpposite:
        point = GetHorizontalPoint(container, mLeftType, mLeft) + offset;
        break;
    }
    return point;
}

KEPT UILayoutUtility::GetVerticalPoint(const GERectangle &container, U32 type, float offset) const
{
    KEPT point = 0.0f;
    switch (type) {
    case kLayoutFromLeft:
        point = container.GetTop() + offset;
        break;
    case kLayoutAfterCenter:
        point = container.GetTop() + (container.GetHeight() * 0.5f + offset);
        break;
    case kLayoutBeforeCenter:
        point = container.GetTop() + (container.GetHeight() * 0.5f - offset);
        break;
    case kLayoutFromRight:
        point = container.GetBottom() - offset;
        break;
    case kLayoutProportional:
        point = container.GetTop() + container.GetHeight() * offset;
        break;
    case kLayoutFromOpposite:
        point = GetVerticalPoint(container, mTopType, mTop) + offset;
        break;
    }
    return point;
}

void UILayoutUtility::OffsetBottom(S32 offset, U32 size)
{
    switch (mBottomType) {
    case kLayoutFromLeft:
    case kLayoutAfterCenter:
    case kLayoutFromOpposite:
        mBottom += (KEPT)offset;
        break;
    case kLayoutBeforeCenter:
    case kLayoutFromRight:
        mBottom -= (KEPT)offset;
        break;
    case kLayoutProportional:
        mBottom += (KEPT)offset / (KEPT)(size - 1);
        break;
    }
}

void UILayoutUtility::OffsetLeft(S32 offset, U32 size)
{
    switch (mLeftType) {
    case kLayoutFromLeft:
    case kLayoutAfterCenter:
    case kLayoutFromOpposite:
        mLeft += (KEPT)offset;
        break;
    case kLayoutBeforeCenter:
    case kLayoutFromRight:
        mLeft -= (KEPT)offset;
        break;
    case kLayoutProportional:
        mLeft += (KEPT)offset / (KEPT)(size - 1);
        break;
    }
}

void UILayoutUtility::OffsetTop(S32 offset, U32 size)
{
    switch (mTopType) {
    case kLayoutFromLeft:
    case kLayoutAfterCenter:
    case kLayoutFromOpposite:
        mTop += (KEPT)offset;
        break;
    case kLayoutBeforeCenter:
    case kLayoutFromRight:
        mTop -= (KEPT)offset;
        break;
    case kLayoutProportional:
        mTop += (KEPT)offset / (KEPT)(size - 1);
        break;
    }
}

// The original looks at the left edge's type, not at the right one's
// (docs/BUGS.md).
void UILayoutUtility::OffsetRight(S32 offset, U32 size)
{
    switch (mLeftType) {
    case kLayoutFromLeft:
    case kLayoutAfterCenter:
    case kLayoutFromOpposite:
        mRight += (KEPT)offset;
        break;
    case kLayoutBeforeCenter:
    case kLayoutFromRight:
        mRight -= (KEPT)offset;
        break;
    case kLayoutProportional:
        mRight += (KEPT)offset / (KEPT)(size - 1);
        break;
    }
}
