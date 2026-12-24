#include "UIEMouseWheelScroll.h"

#include "ErrorSystem.h"
#include "UIControl.h"
#include "UIForm.h"
#include "UIManager.h"

UIEMouseWheelScroll::UIEMouseWheelScroll()
{
}

UIEMouseWheelScroll::~UIEMouseWheelScroll()
{
}

S32 UIEMouseWheelScroll::ProcessEvent(UIForm *form, UIEntity *)
{
    UIControl *control = form->GetMouseOverControl();
    if (control != 0) {
        S32 amount = UIManager::GetMouseWheelScrollAmount();
        control->MouseWheelTurned(amount);
    }
    return keseOK;
}
