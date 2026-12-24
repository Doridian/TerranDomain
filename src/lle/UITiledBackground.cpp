#include "UITiledBackground.h"

#include "ErrorSystem.h"
#include "UMath.h"

UITiledBackground::UITiledBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                                     const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                                     U32 drawPriority, bool isVisible)
    : UIBitmapBackground(id, textureFileName, description, textureRectangle, layout, form, drawPriority, isVisible)
{
}

UITiledBackground::~UITiledBackground()
{
}

S32 UITiledBackground::DrawBackground(const GERectangle &rectangle)
{
    S32 result = keseOK;
    GERectangle part;

    if (rectangle.And(mRectangle, part)) {
        float width = mTextureRectangle.GetWidth() - 1.0f;
        float height = mTextureRectangle.GetHeight() - 1.0f;
        U32 firstRow = UMFloor((part.GetTop() - mRectangle.GetTop()) / height);
        U32 lastRow = UMFloor((part.GetBottom() - mRectangle.GetTop()) / height);
        U32 firstColumn = UMFloor((part.GetLeft() - mRectangle.GetLeft()) / width);
        U32 lastColumn = UMFloor((part.GetRight() - mRectangle.GetLeft()) / width);
        result = DrawTiledBackground(part, firstRow, lastRow, firstColumn, lastColumn, width, height);
    }
    return result;
}

S32 UITiledBackground::DrawTiledBackground(const GERectangle &rectangle, U32 firstRow, U32 lastRow, U32 firstColumn,
                                           U32 lastColumn, float tileWidth, float tileHeight)
{
    S32 result = keseOK;
    GERectangle tile;
    GERectangle part;

    for (U32 row = firstRow; row <= lastRow; row++) {
        for (U32 column = firstColumn; column <= lastColumn; column++) {
            GE2DPoint location(mRectangle.GetLeft() + column * (tileWidth + 1.0f),
                               mRectangle.GetTop() + row * (tileHeight + 1.0f));
            tile.SetTopLeft(location);
            tile.SetRight(location.GetX() + tileWidth);
            tile.SetBottom(location.GetY() + tileHeight);
            tile.RoundToNearest();
            if (tile.And(rectangle, part)) {
                part.RoundToNearest();
                result = DrawStrectchedBackground(tile, part);
            }
        }
    }
    return result;
}
