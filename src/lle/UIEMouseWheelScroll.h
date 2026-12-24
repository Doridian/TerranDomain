// UIEMouseWheelScroll: a form's event for the mouse's wheel unless it gets
// another: the control under the mouse scrolls (lle's exports).
#ifndef LLE_UIEMOUSEWHEELSCROLL_H
#define LLE_UIEMOUSEWHEELSCROLL_H

#include "UIEvent.h"

class LLE_API UIEMouseWheelScroll : public UIEvent {
public:
    UIEMouseWheelScroll();
    virtual ~UIEMouseWheelScroll();

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(UIEMouseWheelScroll, 0xc);

#endif
