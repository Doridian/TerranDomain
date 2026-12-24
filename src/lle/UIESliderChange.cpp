#include "UIESliderChange.h"

#include "ErrorSystem.h"
#include "UISlider.h"
#include "UITextLabel.h"

S32 UIESliderChange::ProcessEvent(UIForm *, UIEntity *entity)
{
    UWideString text;
    float value = (((UISlider *)entity)->GetCurrentRangeValue() * mModifier) + mOffset;
    if (mStrings.find(value) != mStrings.end())
        sprintf(text, "%s", (const char *)mStrings[value]);
    else
        sprintf(text, "%g", value);
    mLabel->SetText(text);
    return keseOK;
}
