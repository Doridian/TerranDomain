// UIDualButton: a button for the mouse's right button too (lle's exports).
#ifndef LLE_UIDUALBUTTON_H
#define LLE_UIDUALBUTTON_H

#include "UIButton.h"

// the database's numbers, the names are ours
enum {
    kTriggerRightButtonDown = 0x3f5,
    kTriggerRightButtonUp = 0x3f6
};

class LLE_API UIDualButton : public UIButton {
public:
    UIDualButton(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GERectangle &rectangle,
                 UIForm *form, U32 index, U32 borderThickness);
    virtual ~UIDualButton();

protected:
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();
};

ASSERT_SIZE(UIDualButton, 0x104);

#endif
