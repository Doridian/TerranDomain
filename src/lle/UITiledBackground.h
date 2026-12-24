// UITiledBackground: a texture's part, side by side and below each other, and
// its two that tile one way and stretch the other (lle's exports).
#ifndef LLE_UITILEDBACKGROUND_H
#define LLE_UITILEDBACKGROUND_H

#include "UIBitmapBackground.h"

class LLE_API UITiledBackground : public UIBitmapBackground {
public:
    UITiledBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                      const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                      U32 drawPriority, bool isVisible);
    virtual ~UITiledBackground();

    virtual S32 DrawBackground(const GERectangle &rectangle);
    // of those tiles what's in the rectangle; the last ones are drawn, too
    virtual S32 DrawTiledBackground(const GERectangle &rectangle, U32 firstRow, U32 lastRow, U32 firstColumn,
                                    U32 lastColumn, float tileWidth, float tileHeight);
};

ASSERT_SIZE(UITiledBackground, 0x7c);

#endif
