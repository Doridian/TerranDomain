// The events of the form that a predefined civilization is chosen in (EEUIEPDCS*). The original has them in "UI
// Events\", but the file's name isn't known.
#include "../lle/ISKeyboard.h"
#include "../lle/UIForm.h"
#include "../lle/UIHotKey.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "CivilizationBuilder.h"
#include "EECBUIListBox.h"
#include "EECivilizationManager.h"
#include "EEClient.h"
#include "EEMessages.h"
#include "EEUIEPDCSFormOpen.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The form's controls, and the texts (our names)
const U32 kCancelButton = 0;
const U32 kOkButton = 1;
const U32 kCivList = 3;
const U32 kUpgradeList = 4;
const U32 kStateLabel = 5;                      // over the list of upgrades: that they are loaded, or that it failed
const S32 kStringNoFile = 0x1bf0;
const S32 kStringLoading = 0x7c62;
const S32 kStringNoneSelected = 0x7c66;

// DirectInput's codes (our names)
const U32 kKeyEnter = 0x1c;
const U32 kKeyPadEnter = 0x9c;

// Less is inline in the original than in ours (docs/GAMECODE.md)
#define LESS_INLINING words.size()

S32 EEUIEPDCSFormOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    EECBUIListBox *civs = (EECBUIListBox *)form->GetControl(kCivList);
    EECBUIListBox *upgrades = (EECBUIListBox *)form->GetControl(kUpgradeList);
    UIEvent *event;

    event = new EEUIEPDCSCancel;
    form->GetControl(kCancelButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    event = new EEUIEPDCSOk;
    form->GetControl(kOkButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Reference();
    event->Reference();
    event->Reference();
    form->AddHotKey(kKeyEnter, UIHotKey::kNoKey, UIHotKey::kNoKey, UIHotKey::kNoKey, event, 0, 0, 0, 0, false);
    form->AddHotKey(kKeyPadEnter, UIHotKey::kNoKey, UIHotKey::kNoKey, UIHotKey::kNoKey, event, 0, 0, 0, 0, false);
    civs->SetTriggerEvent(kTriggerDoublePressed, event);
    event->Dereference();
    event->Dereference();
    event = new EEUIEPDCSSelectCiv;
    civs->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIEPDCSClearCivStats;
    civs->SetTriggerEvent(kTriggerLineDown, event);
    event->Dereference();

    civs->SetIsSorted(false);
    civs->SetAutoSelect(false);
    civs->SetCategoryColor(GEColor(0.0f, 0.0f, 0.39f));
    upgrades->SetAutoSelect(false);
    upgrades->SetShowsCosts(false);
    upgrades->SetCanSelect(false);
    upgrades->SetIsSorted(true);
    upgrades->SetCategoryColor(GEColor(0.18f, 0.18f, 0.28f));
    DAT_00913bd8.FUN_00669654(civs);
    form->SetTabStop(kCivList);
    if (civs->GetHasSelection() == true)
        civs->GetTriggerEvent(kTriggerSelectionChanged)->ProcessEvent(form, civs);
    EEWorld::DAT_00918300.FUN_0052f7f6();
    return 0;
}

// The mouse is pressed on a title, or on nothing
S32 EEUIEPDCSClearCivStats::ProcessEvent(UIForm *, UIEntity *)
{
    U32 index;
    UIForm *form = gUIManager->GetFormByID(kFormPredefinedCivilizations);
    EECBUIListBox *upgrades = (EECBUIListBox *)form->GetControl(kUpgradeList);
    EECBUIListBox *civs = (EECBUIListBox *)form->GetControl(kCivList);

    if (civs->GetCurrentSelection(index) != 0 || index == 0)
        upgrades->DeleteAllEntries();
    return 0;
}

// Which file the selected civilization is in
static S32 FUN_005d57ee(UWideString &file)
{
    std::vector<DbPremadeCivRow> civs;
    std::vector<UWideString> words;
    UWideString name;
    UWideString civName;
    UWideString line;
    UWideString unused;
    UWideString found("");
    UIForm *form = gUIManager->GetFormByID(kFormPredefinedCivilizations);
    EECBUIListBox *list = (EECBUIListBox *)form->GetControl(kCivList);
    U32 index;
    S32 result = 3;

    if (list->GetCurrentSelection(index) == 0) {
        line = list->GetData(index);
        line.Tokenize(EECBUIListBox::DAT_00943418, words);
        if (words.size() > 2) {
            name = words[1];
            DAT_00913bd8.FUN_006695b2(civs);
            for (U32 i = 0; i < civs.size(); i++) {
                gResource->GetString(civs[i].nameString, civName);
                if (civName == name) {
                    found = civs[i].name;
                    break;
                }
            }
            if (found.GetLength() > 0) {
                file = found;
                result = 0;
            }
        }
    }
    LESS_INLINING;
    return result;
}

// What it has bought is read by another event, so that the form can say that before
S32 EEUIEPDCSSelectCiv::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString file;
    UWideString text;
    EECBUIListBox *upgrades = (EECBUIListBox *)form->GetControl(kUpgradeList);
    UITextLabel *label = (UITextLabel *)form->GetControl(kStateLabel);

    upgrades->DeleteAllEntries();
    if (FUN_005d57ee(file) == 0) {
        EEUIEPDCSLoadCiv *event = new EEUIEPDCSLoadCiv;

        event->mFile = UString(file);
        gResource->GetString(kStringLoading, text);
        label->SetText(text);
        label->SetDisplayMode(kDisplayShown);
        gUserInterfaceThread->FUN_00661cf8(event, NULL);
        event->Dereference();
    }
    return 0;
}

S32 EEUIEPDCSLoadCiv::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString text;
    UWideString name;
    std::vector<unsigned short> bought;
    UIForm *form = gUIManager->GetFormByID(kFormPredefinedCivilizations);
    EECBUIListBox *civs = (EECBUIListBox *)form->GetControl(kCivList);
    EECBUIListBox *upgrades = (EECBUIListBox *)form->GetControl(kUpgradeList);
    UITextLabel *label = (UITextLabel *)form->GetControl(kStateLabel);

    if (civs != NULL && upgrades != NULL && label != NULL) {
        if (FUN_006685be(mFile, FUN_00667d5a(false), name, bought) == keseOK) {
            upgrades->FUN_006669f8(bought);
            label->SetDisplayMode(kDisplayHidden);
        } else {
            civs->FUN_00666bb5();
            gResource->GetString(kStringNoFile, text);
            label->SetText(text);
        }
    }
    return 0;
}

S32 EEUIEPDCSOk::ProcessEvent(UIForm *, UIEntity *)
{
    std::vector<unsigned short> bought;
    UWideString file;
    UWideString text;
    UWideString name;

    if (FUN_005d57ee(file) == 0) {
        S32 result = FUN_006685be(UString(file), FUN_00667d5a(false), name, bought);

        if (result == keseOK) {
            EEMCivUpgradesRequested *message =
                new EEMCivUpgradesRequested((unsigned char)EEWorld::DAT_00918300.mOwnPlayer, bought, name, 0);

            if (DAT_0091984c->GetIsMultiplayerSession()) {
                DAT_0091984c->ProcessLocalUserInput(message, kNESlotServer);
            } else {
                message->Execute();
                message->Dereference();
            }
            gUserInterfaceThread->FUN_00661db4(NULL);
        } else {
            gResource->GetString(kStringNoFile, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }
    } else {
        gResource->GetString(kStringNoneSelected, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
    return 0;
}

S32 EEUIEPDCSCancel::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetManager()->Pop();
    return 0;
}
