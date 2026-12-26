#include "EEUIEElevationTool.h"

#include "../lle/UIForm.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "EEUIFSEElevation.h"

S32 EEUIEElevationTool::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UISlider *levels = (UISlider *)form->GetControlById(kElevationLevelSlider);
    UISlider *mountains = (UISlider *)form->GetControlById(kElevationMountainSlider);
    UIControl *title = form->GetControlById(kElevationTitle);
    UIControl *highest = form->GetControlById(kElevationTitle2);
    UITextLabel *value = (UITextLabel *)form->GetControlById(kElevationValue);

    switch (((UIControl *)entity)->GetID()) {
    case kElevationLevels:
        mountains->SetDisplayMode(kDisplayHidden);
        levels->SetDisplayMode(kDisplayShown);
        title->SetDisplayMode(kDisplayShown);
        highest->SetDisplayMode(kDisplayShown);
        value->SetDisplayMode(kDisplayShown);
        value->SetText(kElevationHighest - levels->GetCurrentRangeValue());
        break;
    case kElevationMountains:
        mountains->SetDisplayMode(kDisplayShown);
        levels->SetDisplayMode(kDisplayHidden);
        title->SetDisplayMode(kDisplayShown);
        highest->SetDisplayMode(kDisplayShown);
        value->SetDisplayMode(kDisplayShown);
        value->SetText((S32)(40.0f - mountains->GetCurrentRangeValue() * 4.0f));
        break;
    case kElevationSmooth:
        mountains->SetDisplayMode(kDisplayHidden);
        levels->SetDisplayMode(kDisplayHidden);
        title->SetDisplayMode(kDisplayHidden);
        highest->SetDisplayMode(kDisplayHidden);
        value->SetDisplayMode(kDisplayHidden);
        break;
    }
    return 0;
}
