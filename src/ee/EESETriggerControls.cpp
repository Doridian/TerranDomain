#include "EESETriggerControls.h"

#include "../lle/UICheckBox.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIForm.h"
#include "../lle/UISlider.h"
#include "../lle/UITextLabel.h"
#include "../lle/UITriStateCheckBox.h"
#include "../lle/UResourceFile.h"
#include "EEACenterCamera.h"
#include "EEScenarioManager.h"
#include "EESETriggerScreen.h"
#include "EESETSArea.h"
#include "EESETSComboBoxes.h"
#include "EESETSCondition.h"
#include "EESETSEffect.h"
#include "EESETSObject.h"
#include "EESETSTrigger.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <stdio.h>

#define SCREEN(form) ((EEUIFScenarioEditor *)(form))->FUN_005604ba()
// the same
#define INLINE_SCREEN(form)                                                                                           \
    ((EESETriggerScreen *)((EEUIFScenarioEditor *)(form))->mGroups[EEUIFScenarioEditor::kPageTriggers])

S32 EESEEShowTab::ProcessEvent(UIForm *form, UIEntity *entity)
{
    SCREEN(form)->FUN_0056cb0e(((UIControl *)entity)->GetID());
    return 0;
}

S32 EESEESelectEntry::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056c754();
    return 0;
}

S32 EESEENewEntry::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056ce37();
    return 0;
}

S32 EESEEDuplicateEntry::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056cab8();
    return 0;
}

S32 EESEEDeleteEntry::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056c9c2();
    return 0;
}

S32 EESEEIncPriority::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056cd87();
    return 0;
}

S32 EESEEDecPriority::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056c955();
    return 0;
}

S32 EESEEAlphaSort::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056c6fe();
    return 0;
}

S32 EESEEShowDebugIDs::ProcessEvent(UIForm *form, UIEntity *)
{
    bool &showsIDs = EEWorld::DAT_00918300.GetScenarioManager()->mShowsIDs;

    showsIDs = !showsIDs;
    SCREEN(form)->FUN_0056c754();
    return 0;
}

S32 EESEESelectName::ProcessEvent(UIForm *form, UIEntity *)
{
    SCREEN(form)->FUN_0056cfd5();
    return 0;
}

S32 EESEEObjectDetail::ProcessEvent(UIForm *form, UIEntity *entity)
{
    U32 id = ((UIControl *)entity)->GetID();

    ((EESETSObject *)SCREEN(form)->GetTab(kTriggersTabObjects))->FUN_00583475(id == kTriggersObjectSelect);
    if (!((EESETSObject *)SCREEN(form)->GetTab(kTriggersTabObjects))->FUN_0058223d()) {
        gUIManager->GetScenarioEditor()->FUN_0058f623();
        ((EESETSObject *)INLINE_SCREEN(form)->GetTab(kTriggersTabObjects))->FUN_00581950();
        ((EEUIFScenarioEditor *)form)->FUN_0058f623();
        ((EESETSObject *)INLINE_SCREEN(form)->GetTab(kTriggersTabObjects))->ClearUnits();
    }
    ((EESETSObject *)INLINE_SCREEN(form)->GetTab(kTriggersTabObjects))->FUN_0058281d();
    return 0;
}

S32 EESEEObjectCheck::ProcessEvent(UIForm *form, UIEntity *entity)
{
    ((EESETSObject *)INLINE_SCREEN(form)->GetTab(kTriggersTabObjects))->FUN_00582c2a((UITriStateCheckBox *)entity);
    return 0;
}

S32 EESEEObjectUnitSelect::ProcessEvent(UIForm *form, UIEntity *entity)
{
    U32 index;

    if (((UILBString *)entity)->GetCurrentSelection(index) == 0) {
        EEUIFScenarioEditor *editor = (EEUIFScenarioEditor *)form;

        if (index < editor->FUN_005604a1()) {
            EEACenterCamera *center = new EEACenterCamera;

            center->FUN_00401fa1(editor->GetSelected(index));
            center->Dereference();
        }
    }
    return 0;
}

S32 EESEEAreaCheck::ProcessEvent(UIForm *form, UIEntity *entity)
{
    ((EESETSArea *)SCREEN(form)->GetTab(kTriggersTabAreas))->FUN_0056dbeb(((UIComboBox *)entity)->GetSelection() == 0);
    return 0;
}

S32 EESEECenterCameraOnArea::ProcessEvent(UIForm *form, UIEntity *)
{
    GE2DPoint middle;

    if (((EESETSArea *)SCREEN(form)->GetTab(kTriggersTabAreas))->FUN_0056d9f3(middle)) {
        EEACenterCamera *center = new EEACenterCamera;

        center->FUN_00401f3e((U32)middle.GetX(), (U32)middle.GetY());
        center->Dereference();
    }
    return 0;
}

S32 EESEETriggerOperator::ProcessEvent(UIForm *form, UIEntity *entity)
{
    ((EESETSTrigger *)SCREEN(form)->GetTab(kTriggersTabTriggers))->FUN_00586437(((UIControl *)entity)->GetID());
    return 0;
}

S32 EESEETriggerConditionTimer::ProcessEvent(UIForm *form, UIEntity *entity)
{
    if (((UICheckBox *)entity)->GetIsChecked()) {
        form->GetControlById(kTriggersHoldSeconds)->SetDisplayMode(kDisplayShown);
        form->GetControlById(kTriggersHoldLabel)->SetDisplayMode(kDisplayShown);
    } else {
        form->GetControlById(kTriggersHoldSeconds)->SetDisplayMode(kDisplayHidden);
        form->GetControlById(kTriggersHoldLabel)->SetDisplayMode(kDisplayHidden);
    }
    return 0;
}

S32 EESEETriggerChangeIndex::ProcessEvent(UIForm *form, UIEntity *entity)
{
    switch (((UIControl *)entity)->GetID()) {
    case kTriggersFirstConditionsUp:
        ((EESETSTrigger *)SCREEN(form)->GetTab(kTriggersTabTriggers))->FUN_005604c4();
        break;
    case kTriggersFirstConditionsDown:
        ((EESETSTrigger *)SCREEN(form)->GetTab(kTriggersTabTriggers))->FUN_005604f2();
        break;
    case kTriggersFirstEffectsUp:
        ((EESETSTrigger *)SCREEN(form)->GetTab(kTriggersTabTriggers))->FUN_005604db();
        break;
    case kTriggersFirstEffectsDown:
        ((EESETSTrigger *)SCREEN(form)->GetTab(kTriggersTabTriggers))->FUN_00560509();
        break;
    }
    return 0;
}

S32 EESEETriggerRemove::ProcessEvent(UIForm *form, UIEntity *entity)
{
    ((EESETSTrigger *)SCREEN(form)->GetTab(kTriggersTabTriggers))->FUN_00586a33(((UIControl *)entity)->GetID());
    return 0;
}

S32 EESEEChangeConditionType::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EESETSCondition *)SCREEN(form)->GetTab(kTriggersTabConditions))->FUN_0056eeb9();
    return 0;
}

S32 EESEEConditionPlayerResource::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UIControl *amount = form->GetControlById(kTriggersConditionNumberFirst);
    UIControl *players = form->GetControlById(kTriggersConditionPlayersFirst + 1);
    UIControl *quantity = form->GetControlById(kTriggersConditionListFirst + 2);

    if (((UIControl *)entity)->GetID() == kTriggersConditionRadioFirst) {
        amount->SetDisplayMode(kDisplayShown);
        players->SetDisplayMode(kDisplayHidden);
        quantity->SetDisplayMode(kDisplayHidden);
    } else {
        amount->SetDisplayMode(kDisplayHidden);
        players->SetDisplayMode(kDisplayShown);
        quantity->SetDisplayMode(kDisplayShown);
    }
    return 0;
}

S32 EESEESliderChange::ProcessEvent(UIForm *, UIEntity *entity)
{
    UWideString text;

    sprintf(text, mFormat, (double)(((UISlider *)entity)->GetCurrentRangeValue() * mModifier + mOffset));
    mLabel->SetText(text);
    return 0;
}

S32 EESEECheckDisplay::ProcessEvent(UIForm *, UIEntity *entity)
{
    U32 mode = ((UICheckBox *)entity)->GetIsChecked() ? kDisplayShown : kDisplayHidden;
    U32 i;

    for (i = 0; i < mControls.size(); i++)
        mControls[i]->SetDisplayMode(mode);
    return 0;
}

S32 EESEEUseObjectArea::ProcessEvent(UIForm *, UIEntity *entity)
{
    FUN_0056054d(mList, mLabel, entity == mArea);
    mList->SetCurrentSelection(0);
    return 0;
}

void FUN_0056054d(EESETSEScenarioComboBox *list, UITextLabel *label, bool isArea)
{
    UWideString text;
    std::vector<UWideString> names;
    U32 i;

    if (isArea == true) {
        EEWorld::DAT_00918300.GetScenarioManager()->FUN_005a3187(names);
        gResource->GetString(0x765f, text);
        list->mKind = kReferenceAreas;
    } else {
        EEWorld::DAT_00918300.GetScenarioManager()->FUN_005a371b(names);
        gResource->GetString(0x765e, text);
        list->mKind = kReferenceObjects;
    }
    label->SetText(text);
    list->DeleteAllEntries();
    for (i = 0; i < names.size(); i++)
        list->AppendLine(names[i]);
}

S32 EESEEChangeEffectType::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EESETSEffect *)SCREEN(form)->GetTab(kTriggersTabEffects))->FUN_00572e6a();
    return 0;
}

S32 EESEEChangeEffectAction::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EESETSEffect *)SCREEN(form)->GetTab(kTriggersTabEffects))->FUN_00572e3c();
    return 0;
}
