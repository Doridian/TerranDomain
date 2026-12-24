#include "UIDualButton.h"

#include "ErrorSystem.h"

UIDualButton::UIDualButton(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed,
                           const GERectangle &rectangle, UIForm *form, U32 index, U32 borderThickness)
    : UIButton(id, normal, focused, pressed, rectangle, form, index, borderThickness)
{
}

UIDualButton::~UIDualButton()
{
}

S32 UIDualButton::MouseRButtonDown()
{
    CaptureMouse();
    ButtonDown();
    FireTriggerEvent(kTriggerRightButtonDown);
    return keseOK;
}

S32 UIDualButton::MouseRButtonUp()
{
    MouseMove(GetMouseLocation());
    ReleaseCapturedMouse();
    if (mRectangle.Contains(GetMouseLocation())) {
        ButtonUp();
        FireTriggerEvent(kTriggerRightButtonUp);
    }
    return keseOK;
}
