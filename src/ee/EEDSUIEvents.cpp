// EEDSUI*: the sliders of the panel for testing sounds, each of which sets how loud one sound of the selected unit's
// class is. Its form is never opened in a game that is played.
#include "EEUIEvents.h"

#include "../lle/UIForm.h"
#include "../lle/UIManager.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UWideString.h"
#include "EEComplexUnit.h"
#include "EEGraphicObject.h"
#include "EESoundObject.h"
#include "EEUIManager.h"
#include "EEUnitClass.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

// (our names)
const U32 kFormDebugSound = 22;

enum {
    kSoundCommandOne = 1,
    kSoundCommandTwo,
    kSoundCreated,
    kSoundDying,
    kSoundSelectedOne,
    kSoundSelectedTwo,
    kSoundAttackOne,
    kSoundAttackTwo,
    kSoundWalkOne,
    kSoundWalkTwo
};

// the labels that say how loud, by the numbers above
static U32 DAT_008afbd0[] = {604, 606, 581, 584, 587, 590, 593, 596, 599, 602, 605};

// where the slider stands, from 0 at the bottom to 100
bool FUN_0063de60(UIEntity *entity, S32 &value)
{
    bool result = false;
    UISlider *slider = dynamic_cast<UISlider *>(entity);

    if (slider != NULL) {
        value = 100 - slider->GetCurrentRangeValue();
        result = true;
    }
    return result;
}

bool FUN_0063de94(EEComplexUnit *unit, U32 kind, EESoundObject *&sound)
{
    EEUnitClass *unitClass = unit->mClass;
    EEGraphicObject *graphic = unitClass->mGraphic;
    bool result = true;

    switch (kind) {
    case kSoundCommandOne:
        sound = unitClass->mField_154[0];
        break;
    case kSoundCommandTwo:
        sound = unitClass->mField_154[1];
        break;
    case kSoundCreated:
        sound = unitClass->mField_150;
        break;
    case kSoundDying:
        sound = unitClass->mField_164;
        break;
    case kSoundSelectedOne:
        sound = unitClass->mField_15c[0];
        break;
    case kSoundSelectedTwo:
        sound = unitClass->mField_15c[1];
        break;
    case kSoundAttackOne:
        sound = graphic->mSounds[0];
        break;
    case kSoundAttackTwo:
        sound = graphic->mOtherSounds[0];
        break;
    case kSoundWalkOne:
        sound = graphic->mSounds[13];
        break;
    case kSoundWalkTwo:
        sound = graphic->mOtherSounds[13];
        break;
    default:
        result = false;
    }
    return result;
}

bool FUN_0063df37(UIEntity *entity, U32 kind)
{
    UWideString text;
    bool result = false;
    EEComplexUnit *selected = NULL;
    EESoundObject *sound = NULL;
    S32 value = 0;

    if (FUN_006631f5(selected)) {
        EEComplexUnit *unit = selected->mComplexUnit;

        if (unit != NULL && FUN_0063de60(entity, value) && FUN_0063de94(unit, kind, sound) && sound != NULL) {
            sound->FUN_004aef7f(value * 0.01f);

            UIForm *form = gUIManager->GetFormByID(kFormDebugSound);
            UIControl *control = form->GetControlById(DAT_008afbd0[kind]);
            UITextLabel *label = dynamic_cast<UITextLabel *>(control);

            if (label != NULL) {
                sprintf(text, "%d", value);
                label->SetText(text);
            }
            result = true;
        }
    }
    return result;
}

#define ADJUST(name, kind) \
    S32 name::ProcessEvent(UIForm *, UIEntity *entity) \
    { \
        S32 result = 3; \
\
        if (FUN_0063df37(entity, kind)) \
            result = keseOK; \
        return result; \
    }

ADJUST(EEDSUIAdjustCommandSoundOne, kSoundCommandOne)
ADJUST(EEDSUIAdjustCommandSoundTwo, kSoundCommandTwo)
ADJUST(EEDSUIAdjustCreatedSound, kSoundCreated)
ADJUST(EEDSUIAdjustDyingSound, kSoundDying)
ADJUST(EEDSUIAdjustSelectedSoundOne, kSoundSelectedOne)
ADJUST(EEDSUIAdjustSelectedSoundTwo, kSoundSelectedTwo)
ADJUST(EEDSUIAdjustAttackSoundOne, kSoundAttackOne)
ADJUST(EEDSUIAdjustAttackSoundTwo, kSoundAttackTwo)
ADJUST(EEDSUIAdjustWalkSoundOne, kSoundWalkOne)
ADJUST(EEDSUIAdjustWalkSoundTwo, kSoundWalkTwo)

S32 EEDSUIHideDebugSoundPanel::ProcessEvent(UIForm *, UIEntity *)
{
    gUIManager->Pop();
    return keseOK;
}
