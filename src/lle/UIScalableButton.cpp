#include "UIScalableButton.h"

#include "ErrorSystem.h"
#include "GERasterizer.h"
#include "GESurface.h"
#include "GETexture.h"

UIScalableButton::UIScalableButton(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed,
                                   const GERectangle &normalMiddle, const GERectangle &focusedMiddle,
                                   const GERectangle &pressedMiddle, const GERectangle &textRectangle,
                                   const GERectangle &rectangle, UIForm *form, U32 index)
    : UIButton(id, normal, focused, pressed, rectangle, form, index, 0)
{
    mNormalMiddle = normalMiddle;
    mFocusedMiddle = focusedMiddle;
    mPressedMiddle = pressedMiddle;
    mTextRectangle = textRectangle;
}

S32 UIScalableButton::CopyData()
{
    switch (mState) {
    case kButtonPressed:
        mCopiedMiddle = mPressedMiddle;
        break;
    case kButtonFocused:
        if (mFocusedBitmap != 0) {
            mCopiedMiddle = mFocusedMiddle;
            break;
        }
    case kButtonNormal:
        mCopiedMiddle = mNormalMiddle;
        break;
    }
    return UIButton::CopyData();
}

S32 UIScalableButton::DrawPolygons()
{
    S32 result = keseOK;
    GERectangle texture;
    GERectangle place;

    if (mCopiedBitmap != 0) {
        // the left end
        texture.SetLeft(0.0f);
        texture.SetTop(mCopiedMiddle.GetTop());
        texture.SetRight(mCopiedMiddle.GetLeft() + 1.0f);
        texture.SetBottom(mCopiedMiddle.GetBottom());
        place.SetLeft(mCopiedDrawRectangle.GetLeft());
        place.SetRight(mCopiedDrawRectangle.GetLeft() + texture.GetRight() - 1.0f);
        place.SetTop(mCopiedDrawRectangle.GetTop());
        place.SetBottom(mCopiedDrawRectangle.GetBottom());
        mCopiedBitmap->ComputeStretchedCoordsAndScale(place, place, texture, GetScreenIndex());
        mCopiedBitmap->SetLocation(mCopiedDrawRectangle.GetTopLeft());
        result = GetRasterizer()->Draw(mCopiedBitmap, GetScreenIndex());

        // the right one
        texture.SetLeft(mCopiedMiddle.GetRight() + 1.0f);
        texture.SetTop(mCopiedMiddle.GetTop());
        texture.SetRight((float)mCopiedBitmap->GetTexture(GetScreenIndex())->GetWidth());
        texture.SetBottom(mCopiedMiddle.GetBottom());
        place.SetLeft(mCopiedDrawRectangle.GetRight() - texture.GetWidth() + 1.0f);
        place.SetRight(mCopiedDrawRectangle.GetRight());
        mCopiedBitmap->ComputeStretchedCoordsAndScale(place, place, texture, GetScreenIndex());
        mCopiedBitmap->SetLocation(place.GetTopLeft());
        result = GetRasterizer()->Draw(mCopiedBitmap, GetScreenIndex());

        // the middle
        texture = mCopiedMiddle;
        place.SetLeft(mCopiedDrawRectangle.GetLeft() + texture.GetLeft() + 1.0f);
        place.SetRight(mCopiedDrawRectangle.GetRight()
                       - (mCopiedBitmap->GetTexture(GetScreenIndex())->GetWidth() - texture.GetRight()) + 1.0f);
        mCopiedBitmap->ComputeStretchedCoordsAndScale(place, place, texture, GetScreenIndex());
        mCopiedBitmap->SetLocation(place.GetTopLeft());
        result = GetRasterizer()->Draw(mCopiedBitmap, GetScreenIndex());
    }
    return result;
}

void UIScalableButton::SetLocation(const GE2DPoint &location)
{
    UIButton::SetLocation(location);
}
