#include "UIStretchedTiledBackground.h"

#include "ErrorSystem.h"
#include "UMath.h"
#ifdef PORT
#include "../common/Look.h"
#include "UIForm.h"
#endif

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
#ifdef PORT
        // A bar that bridges a wide picture has more tiles, not wider ones, and those in the middle stay under what is there
        float plain = (mLayout.GetRightOffset() - mLayout.GetLeftOffset())
            * LookGetPlainWidth(gLook.mWidth, gLook.mHeight);
        float excess = mRectangle.GetWidth() - plain;
        if (mForm->mIsAtSides && gLook.mWidth != 0 && excess > 8.0f && mLayout.GetLeftOffsetType() == kLayoutProportional
            && mLayout.GetRightOffsetType() == kLayoutProportional) {
            float width = plain / mTileWidthPercent;
            float height = mRectangle.GetHeight() / mTileHeightPercent;
            float start = mRectangle.GetLeft() + UMFloor(excess * 0.5f);

            for (S32 column = UMFloor((part.GetLeft() - start) / width); start + column * width <= part.GetRight(); column++) {
                GERectangle tile(start + column * width, mRectangle.GetTop(), start + (column + 1) * width - 1.0f,
                                 mRectangle.GetTop() + height);
                GERectangle shown;

                tile.RoundToNearest();
                if (tile.And(part, shown)) {
                    shown.RoundToNearest();
                    result = DrawStrectchedBackground(tile, shown);
                }
            }
            return result;
        }
#endif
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
