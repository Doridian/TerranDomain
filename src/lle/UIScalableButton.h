// UIScalableButton: a button whose picture is as high as the button, with its ends as they are and only the
// middle stretched (UIControlsTable makes it; its name is from the RTTI, it isn't exported).
#ifndef LLE_UISCALABLEBUTTON_H
#define LLE_UISCALABLEBUTTON_H

#include "UIButton.h"

class UIScalableButton : public UIButton {
public:
    // each picture's rectangle is its middle, in the texture's pixels
    UIScalableButton(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed,
                     const GERectangle &normalMiddle, const GERectangle &focusedMiddle,
                     const GERectangle &pressedMiddle, const GERectangle &textRectangle, const GERectangle &rectangle,
                     UIForm *form, U32 index);
    virtual ~UIScalableButton() {}

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual void SetLocation(const GE2DPoint &location);

private:
    GERectangle mNormalMiddle;
    GERectangle mFocusedMiddle;
    GERectangle mPressedMiddle;
    GERectangle mCopiedMiddle;          // the state's
};

ASSERT_SIZE(UIScalableButton, 0x144);

#endif
