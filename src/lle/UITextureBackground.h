// UITextureBackground: a background from a texture, or a part of one; what's
// drawn is its descendants' (lle's exports).
#ifndef LLE_UITEXTUREBACKGROUND_H
#define LLE_UITEXTUREBACKGROUND_H

#include "GETextureManager.h"
#include "UIBackground.h"
#include "UString.h"

class LLE_API UITextureBackground : public UIBackground {
public:
    UITextureBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                        const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                        U32 drawPriority, bool isVisible)
        : UIBackground(id, layout, form, drawPriority, isVisible), mTextureRectangle(textureRectangle),
          mTextureFileName(textureFileName), mTextureDescription(description)
    {
    }
    virtual ~UITextureBackground() {}

    const GETextureDescription &GetTextureDescription() const { return mTextureDescription; }
    const UString &GetTextureFileName() const { return mTextureFileName; }
    const GERectangle &GetTextureRectangle() const { return mTextureRectangle; }
    void SetTextureDescription(GETextureDescription &description) { mTextureDescription = description; }
    void SetTextureRectangle(GERectangle &rectangle) { mTextureRectangle = rectangle; }

protected:
    GERectangle mTextureRectangle;              // in the texture's pixels
    UString mTextureFileName;                   // or empty: SetBitmapTexture gives one
    GETextureDescription mTextureDescription;
};

ASSERT_SIZE(UITextureBackground, 0x78);

#endif
