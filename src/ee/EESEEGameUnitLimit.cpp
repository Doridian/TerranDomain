#include "EESEPlayerControls.h"

#include "../lle/UIForm.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "EEWorld.h"

const S32 kPlayersPart = 0x162;                 // the label's id (our name)

S32 EESEEGameUnitLimit::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UISlider *slider = (UISlider *)entity;
    UITextLabel *label = (UITextLabel *)form->GetControlById(kPlayersPart);

    label->SetText(slider->GetCurrentRangeValue() / (EEWorld::DAT_00918300.mUnknownb8c - 1));      // not for the world
    return UIESliderChange::ProcessEvent(form, entity);
}
