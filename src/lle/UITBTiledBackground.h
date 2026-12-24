// UITBTiledBackground: tiled from the top to the bottom, as wide as the
// background (lle's exports).
#ifndef LLE_UITBTILEDBACKGROUND_H
#define LLE_UITBTILEDBACKGROUND_H

#include "UITiledBackground.h"

class LLE_API UITBTiledBackground : public UITiledBackground {
public:
    UITBTiledBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                        const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                        U32 drawPriority, bool isVisible);
    virtual ~UITBTiledBackground();

    virtual S32 DrawBackground(const GERectangle &rectangle);
};

ASSERT_SIZE(UITBTiledBackground, 0x7c);

#endif
