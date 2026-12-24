// UILRTiledBackground: tiled from the left to the right, as high as the
// background (lle's exports).
#ifndef LLE_UILRTILEDBACKGROUND_H
#define LLE_UILRTILEDBACKGROUND_H

#include "UITiledBackground.h"

class LLE_API UILRTiledBackground : public UITiledBackground {
public:
    UILRTiledBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                        const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                        U32 drawPriority, bool isVisible);
    virtual ~UILRTiledBackground();

    virtual S32 DrawBackground(const GERectangle &rectangle);
};

ASSERT_SIZE(UILRTiledBackground, 0x7c);

#endif
