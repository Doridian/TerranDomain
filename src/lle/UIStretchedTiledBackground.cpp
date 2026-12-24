#include "UIStretchedTiledBackground.h"

#include "ErrorSystem.h"
#include "UMath.h"

UIStretchedTiledBackground::UIStretchedTiledBackground(U32 id, const UString &textureFileName,
                                                       const GETextureDescription &description,
                                                       const GERectangle &textureRectangle, float tileWidthPercent,
                                                       float tileHeightPercent, const UILayoutUtility &layout,
                                                       UIForm *form, U32 drawPriority, bool isVisible)
    : UITiledBackground(id, textureFileName, description, textureRectangle, layout, form, drawPriority, isVisible)
{
    mTileHeightPercent = tileHeightPercent;
    mTileWidthPercent = tileWidthPercent;
}

UIStretchedTiledBackground::~UIStretchedTiledBackground()
{
}

S32 UIStretchedTiledBackground::DrawBackground(const GERectangle &rectangle)
{
    S32 result = keseOK;
    GERectangle part;

    if (rectangle.And(mRectangle, part)) {
        float width = mRectangle.GetWidth() / mTileWidthPercent;
        float height = mRectangle.GetHeight() / mTileHeightPercent;
        U32 firstRow = UMFloor((part.GetTop() - mRectangle.GetTop()) / (height + 1.0f));
        U32 lastRow = UMFloor((part.GetBottom() - mRectangle.GetTop()) / (height + 1.0f));
        U32 firstColumn = UMFloor((part.GetLeft() - mRectangle.GetLeft()) / (width + 1.0f));
        U32 lastColumn = UMFloor((part.GetRight() - mRectangle.GetLeft()) / (width + 1.0f));
        result = DrawTiledBackground(part, firstRow, lastRow, firstColumn, lastColumn, width, height);
    }
    return result;
}
