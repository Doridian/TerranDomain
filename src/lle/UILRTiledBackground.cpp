#include "UILRTiledBackground.h"

#include "ErrorSystem.h"
#include "UMath.h"

UILRTiledBackground::UILRTiledBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                                         const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                                         U32 drawPriority, bool isVisible)
    : UITiledBackground(id, textureFileName, description, textureRectangle, layout, form, drawPriority, isVisible)
{
}

UILRTiledBackground::~UILRTiledBackground()
{
}

S32 UILRTiledBackground::DrawBackground(const GERectangle &rectangle)
{
    S32 result = keseOK;
    GERectangle part;

    if (rectangle.And(mRectangle, part)) {
        float width = mTextureRectangle.GetWidth() - 1.0f;
        float height = mRectangle.GetHeight();
        U32 firstColumn = UMFloor((part.GetLeft() - mRectangle.GetLeft()) / width);
        U32 lastColumn = UMFloor((part.GetRight() - mRectangle.GetLeft()) / width);
        result = DrawTiledBackground(part, 0, 0, firstColumn, lastColumn, width, height);
    }
    return result;
}
