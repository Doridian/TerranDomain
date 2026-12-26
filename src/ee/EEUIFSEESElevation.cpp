#include "EEUIFSEESElevation.h"

#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "EEUIFSEElevation.h"

EEUIFSEESElevation::EEUIFSEESElevation(U32 id, const GE2DPoint &location, U32 height, UIForm *form, U32 index)
    : UISlider(id, GERectangle(location, 20.0f, height), kSliderVertical, form, index, 2)
{
}

EEUIFSEESElevation::~EEUIFSEESElevation()
{
}

void EEUIFSEESElevation::ChangeRange(U32 value)
{
    if (mCurrentRangeValue != value) {
        S32 max = mMaxRange;
        UITextLabel *label = (UITextLabel *)mForm->GetControlById(kElevationValue);
        signed char level = max - value - kElevationLowest;
        label->SetText(level);
    }
    UISlider::ChangeRange(value);
}
