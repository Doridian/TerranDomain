// UIStretchedTiledBackground: tiles that are a part of the screen's size, not
// of the texture's (lle's exports).
#ifndef LLE_UISTRETCHEDTILEDBACKGROUND_H
#define LLE_UISTRETCHEDTILEDBACKGROUND_H

#include "UITiledBackground.h"

class LLE_API UIStretchedTiledBackground : public UITiledBackground {
public:
    UIStretchedTiledBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                               const GERectangle &textureRectangle, float tileWidthPercent, float tileHeightPercent,
                               const UILayoutUtility &layout, UIForm *form, U32 drawPriority, bool isVisible);
    virtual ~UIStretchedTiledBackground();

    virtual S32 DrawBackground(const GERectangle &rectangle);

private:
    float mTileWidthPercent;
    float mTileHeightPercent;
};

ASSERT_SIZE(UIStretchedTiledBackground, 0x84);

#endif
