#include "UILayoutUtility.h"

#include "GERectangle.h"
#ifdef PORT
#include "../common/Look.h"
#include "UMath.h"
#endif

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
#ifdef PORT
    if (gLook.mFillsWindow) {
        CalculateRectangle(container, rectangle, useExclusiveCoords, false, false);
        return;
    }
#endif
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

#ifdef PORT
// Where a part of the game's form goes, by its place at 4:3 from 0 to 1: how far to the right, as a share of what the
// picture is wider. The names are of what is there.
static void PlaceAtSides(float left, float top, float right, float bottom, bool isBackground, float &leftShare,
                         float &rightShare)
{
    bool isTitle = left > 0.23f && right < 0.77f && top < 0.21f;                // the epoch, messages of a scenario
    bool isButton = right - left < 0.1f && right < 0.83f && top > 0.6f && bottom < 0.91f;   // beside a unit's panel
    bool isResource = left > 0.18f && right < 0.82f && top > 0.81f && bottom < 0.945f && !isButton;

    if (isBackground && right - left > 0.45f)                                   // the bars bridge what is between
        leftShare = 0.0f, rightShare = 1.0f;
    else if (isTitle || isResource)
        leftShare = rightShare = 0.5f;
    else if (left >= 0.499f && !isButton && !(top > 0.7f && bottom < 0.8f && right < 0.6f))
        leftShare = rightShare = 1.0f;
    else
        leftShare = rightShare = 0.0f;
}

void UILayoutUtility::CalculateRectangle(const GERectangle &container, GERectangle &rectangle, bool useExclusiveCoords,
                                         bool isAtSides, bool isBackground) const
{
    GERectangle plain = container;
    float excess = 0.0f;
    float leftShare = 0.5f;
    float rightShare = 0.5f;

    // only what lies in the whole picture, not what lies in a form that has been placed already
    if (gLook.mWidth != 0 && container.GetLeft() == 0.0f && container.GetRight() >= gLook.mWidth - 1.0f)
        excess = (float)LookGetExcess(gLook.mWidth, gLook.mHeight);
    plain.SetRight(container.GetRight() - excess);
    rectangle.SetTop(GetVerticalPoint(plain, mTopType, mTop));
    rectangle.SetLeft(GetHorizontalPoint(plain, mLeftType, mLeft));
    rectangle.SetRight(GetHorizontalPoint(plain, mRightType, mRight));
    rectangle.SetBottom(GetVerticalPoint(plain, mBottomType, mBottom));
    if (excess != 0.0f) {
        float width = plain.GetRight() + 1.0f;
        float height = plain.GetBottom() + 1.0f;

        if (rectangle.GetLeft() <= 1.0f && rectangle.GetRight() >= plain.GetRight() - 1.0f)
            leftShare = 0.0f, rightShare = 1.0f;                                // the whole width stays that
        else if (isAtSides)
            PlaceAtSides(rectangle.GetLeft() / width, rectangle.GetTop() / height, rectangle.GetRight() / width,
                         rectangle.GetBottom() / height, isBackground, leftShare, rightShare);
        rectangle.SetLeft(rectangle.GetLeft() + UMFloor(excess * leftShare));
        rectangle.SetRight(rectangle.GetRight() + UMFloor(excess * rightShare));
    }
    rectangle.RoundToNearest();
    if (useExclusiveCoords) {
        rectangle.SetRight(rectangle.GetRight() - 1.0f);
        rectangle.SetBottom(rectangle.GetBottom() - 1.0f);
    }
}
#endif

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
