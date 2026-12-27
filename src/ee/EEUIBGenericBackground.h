// EEUIBGenericBackground: a coloured area with a frame, behind a group of controls or a whole form (from RTTI).
#ifndef EE_EEUIBGENERICBACKGROUND_H
#define EE_EEUIBGENERICBACKGROUND_H

#include "../common/StaticAssert.h"
#include "../lle/UIBitmapBackground.h"

// what is drawn (our names)
const U32 kBackgroundHasFrame = 1;              // lines, and small corners unless it has large ones
const U32 kBackgroundHasLargeCorners = 2;
const U32 kBackgroundHasSideKnobs = 4;          // one in the middle of the left and the right side, which are further in

class EEUIBGenericBackground : public UIBitmapBackground {
public:
    EEUIBGenericBackground(U32 id, const UString &textureFileName, const GETextureDescription &description,
                           const UILayoutUtility &layout, UIForm *form, U32 drawPriority, const GEColor &color,
                           bool isVisible, float opacity, float frameWidthScale, float frameHeightScale, U32 parts);
    virtual ~EEUIBGenericBackground();

    virtual void Open();                        // sets the frame's scale for the window
    virtual S32 DrawBackground(const GERectangle &rectangle);

    void SetFrameScale(float width, float height)       // (our name)
    {
        mFrameWidthScale = width;
        mFrameHeightScale = height;
    }

private:
    // each draws its part of the frame inside the rectangle
    void FUN_0063e443(const GERectangle &rectangle);        // small corners
    void FUN_0063e5d4(const GERectangle &rectangle);        // lines
    void FUN_0063e77c(const GERectangle &rectangle);        // large corners
    void FUN_0063e90f(const GERectangle &rectangle);        // knobs

    void FUN_0063ec01(const GERectangle &part, const GERectangle &whole, bool isTurned, bool isFlippedVertically,
                      bool isFlippedHorizontally);
    // the texture has the left top corner. 0 is that, 1 left bottom, 2 right bottom, 3 right top: reflections of it
    void FUN_0063edda(GEBitmap *bitmap, const GERectangle &textureRectangle, const GERectangle &part,
                      const GERectangle &whole, U32 corner);

    // the names are ours
    float mOpacity;                             // 7c
    float mFrameWidthScale;                     // 80 the window's size by the one that the form was made for
    float mFrameHeightScale;                    // 84
    GEColor mColor;                             // 88
    U32 mParts;                                 // 94
};

ASSERT_SIZE(EEUIBGenericBackground, 0x98);

#endif
