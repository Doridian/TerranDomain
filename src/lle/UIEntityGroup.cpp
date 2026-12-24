#include "UIEntityGroup.h"

#include "ErrorSystem.h"
#include "UIControl.h"
#include "UIForm.h"
#include "UIHotKey.h"
#include "UIManager.h"

#include <algorithm>

void UIEntityGroup::Disable()
{
    mIsDisabled = 1;
    for (S32 i = mEntities.size() - 1; i >= 0; i--) {
        UIEntity *entity = mEntities[i];
        if (entity->GetType() == kEntityControl) {
            UIControl *control = (UIControl *)entity;
            if (control->GetDisplayMode() == kDisplayShown
                && control->GetForm() == control->GetForm()->GetManager()->GetCurrentForm()) {
                control->GetForm()->GetManager()->AddDirtyRectangle(control->GetRectangle(), control->GetForm());
                control->HideControl();
                control->SetDirty(true);
            }
            if (control->GetForm()->GetTabbingOn() && control->GetForm()->GetTabStop() == control->GetIndex())
                control->GetForm()->Tab();
        } else {
            ((UIHotKey *)entity)->SetEnabled(false);
        }
    }
}

void UIEntityGroup::Enable()
{
    mIsDisabled = 0;
    for (S32 i = mEntities.size() - 1; i >= 0; i--) {
        UIEntity *entity = mEntities[i];
        if (entity->GetType() == kEntityControl)
            ((UIControl *)entity)->SetDirty(true);
        else
            ((UIHotKey *)entity)->SetEnabled(true);
    }
}

S32 UIEntityGroup::RemoveEntity(UIEntity *entity)
{
    S32 result = kErrorNotFound;
    std::vector<UIEntity *>::iterator found = std::find(mEntities.begin(), mEntities.end(), entity);
    if (found != mEntities.end()) {
        result = keseOK;
        mEntities.erase(found);
    }
    return result;
}
