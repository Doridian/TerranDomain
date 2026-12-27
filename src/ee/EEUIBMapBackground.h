// EEUIBMapBackground: a scenario's or campaign's picture behind a form (from RTTI). It isn't decompiled yet: this is
// what makes one.
#ifndef EE_EEUIBMAPBACKGROUND_H
#define EE_EEUIBMAPBACKGROUND_H

#include "../common/StaticAssert.h"
#include "../lle/UIBFull.h"

class EEUIBMapBackground : public UIBFull {
public:
    EEUIBMapBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                       const GERectangle &textureRectangle, const UILayoutUtility &layout, UIForm *form,
                       U32 drawPriority, U32 numberColumns, U32 numberRows, bool isVisible)
        : UIBFull(id, textureFileName, description, textureRectangle, layout, form, drawPriority, numberColumns,
                  numberRows, isVisible) {}
    virtual ~EEUIBMapBackground() {}

    virtual S32 LoadBackground();
    virtual S32 DrawBackground(const GERectangle &rectangle);
};

ASSERT_SIZE(EEUIBMapBackground, 0x84);

#endif
