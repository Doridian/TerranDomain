// UIBitmapBackground: a texture's part, stretched over the background's
// rectangle (lle's exports).
#ifndef LLE_UIBITMAPBACKGROUND_H
#define LLE_UIBITMAPBACKGROUND_H

#include "GEBitmap.h"
#include "UITextureBackground.h"

class LLE_API UIBitmapBackground : public UITextureBackground {
public:
    UIBitmapBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                       const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                       U32 drawPriority, bool isVisible);
    virtual ~UIBitmapBackground();

    virtual S32 LoadBackground();
    virtual S32 DrawBackground(const GERectangle &rectangle);
    virtual S32 UnloadBackground();
    // draws the rectangle's part of the whole; the name is the original's
    virtual S32 DrawStrectchedBackground(const GERectangle &whole, const GERectangle &rectangle);

    GEBitmap *GetBitmap() { return mBitmap; }
    void SetBitmapTexture(GETexture *texture);

protected:
    GEBitmap *mBitmap;
};

ASSERT_SIZE(UIBitmapBackground, 0x7c);

#endif
