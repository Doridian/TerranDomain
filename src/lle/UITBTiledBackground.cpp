#include "UITBTiledBackground.h"

#include "ErrorSystem.h"
#include "UMath.h"

UITBTiledBackground::UITBTiledBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                                         const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                                         U32 drawPriority, bool isVisible)
    : UITiledBackground(id, textureFileName, description, textureRectangle, layout, form, drawPriority, isVisible)
{
}

UITBTiledBackground::~UITBTiledBackground()
{
}

S32 UITBTiledBackground::DrawBackground(const GERectangle &rectangle)
{
    S32 result = keseOK;
    GERectangle part;

    if (rectangle.And(mRectangle, part)) {
        float width = mRectangle.GetWidth();
        float height = mTextureRectangle.GetHeight() - 1.0f;
        U32 firstRow = UMFloor((part.GetTop() - mRectangle.GetTop()) / height);
        U32 lastRow = UMFloor((part.GetBottom() - mRectangle.GetTop()) / height);
        result = DrawTiledBackground(part, firstRow, lastRow, 0, 0, width, height);
    }
    return result;
}
