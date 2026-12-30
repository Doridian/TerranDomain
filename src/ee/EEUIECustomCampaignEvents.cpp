// The events of the form that a campaign of a player's is chosen in (EEUIECCCE*). The original has them in "UI Events\",
// but the file's name isn't known.
#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/UIForm.h"
#include "../lle/UIListBox.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"

#include <set>

#include "EECampaignFormManager.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

// The forms, their controls, and the texts (our names)
const U32 kFormCampaignScenarios = 33;
const U32 kFormCustomCampaign = 34;
const U32 kDescriptionLabel = 1;
const U32 kCampaignList = 2;
const U32 kCancelButton = 3;
const U32 kOkButton = 4;
const S32 kStringNoCampaigns = 0x1c07;
const S32 kStringPleaseWait = 0x7c62;

const U32 kExtensionLength = 4;                     // with its dot

static void FUN_004cb7f7(UPTR)
{
    gUserInterfaceThread->FUN_00661db4(NULL);
}

// lists the campaigns on the disk that aren't the game's own
S32 EEUIECCCEFormOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    std::set<UString> files;
    std::set<UString>::iterator at;
    UWideString name;
    UWideString text;
    UWideString extension;
    UString pattern;
    FSFileSpec directory;
    FSPath *path = new FSPath;          // ee's mistake: it stays
    UIForm *campaigns = form->GetManager()->GetFormByID(kFormCustomCampaign);
    UIEvent *event;

    event = new EEUIECCCESelectCampaign;
    campaigns->GetControl(kCampaignList)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIECCCEOk;
    campaigns->GetControl(kOkButton)->SetTriggerEvent(kTriggerLineUp, event);
    event->Dereference();
    event = new EEUIECCCECancel;
    campaigns->GetControl(kCancelButton)->SetTriggerEvent(kTriggerLineUp, event);
    event->Dereference();

    UIListBox<UWideString> *list = (UIListBox<UWideString> *)campaigns->GetControl(kCampaignList);

    list->DeleteAllEntries();
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Campaigns\\");
    path->AddDirectory(directory, true);
    pattern = UString("*") + DAT_009196f8;
    path->ListFiles(pattern, files);
    for (at = files.begin(); at != files.end(); ++at) {
        name = *at;
        if (name.GetLength() > kExtensionLength) {
            extension = name.GetIndexedSubstring(name.GetLength() - kExtensionLength, name.GetLength() - 1);
            extension.ToLower();
            if (extension == (const char *)DAT_009196f8)
                name = name.GetIndexedSubstring(0, name.GetLength() - kExtensionLength - 1);
        }
        if (EECampaignFormManager::FUN_00675bfd(name) <= 0)
            list->AppendLine(name);
    }
    if (list->GetLineCount() == 0) {
        gResource->GetString(kStringNoCampaigns, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, FUN_004cb7f7, true);
    } else
        list->ChangeSelectionIndex(0, true, false);
    return 0;
}

S32 EEUIECCCESelectCampaign::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString error;
    UWideString description;
    UWideString path;
    UWideString name;
    U32 index = 0;
    UIForm *campaigns = form->GetManager()->GetFormByID(kFormCustomCampaign);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    Class_00672a14 *campaign = &manager->mCampaign;
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)campaigns->GetControl(kCampaignList);

    list->GetCurrentSelection(index);

    UITextLabel *label = (UITextLabel *)campaigns->GetControl(kDescriptionLabel);

    name = list->GetData(index);
    path = "Campaigns\\" + name + (const char *)DAT_009196f8;
    if (campaign->FUN_00672f9f(path, error, false)) {
        description = campaign->FUN_00672f86();
        manager->SetCampaignName(name);
        manager->SetRequiredCivilization(campaign->FUN_00672f98());
        manager->SetDescription(campaign->FUN_00672f86());
    } else {
        description = error;
        manager->SetCampaignName("");
        manager->SetRequiredCivilization("");
        manager->SetDescription("");
    }
    label->DeleteArray();
    label->AppendText(description);
    return 0;
}

S32 EEUIECCCEOk::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UIForm *scenarios = form->GetManager()->GetFormByID(kFormCampaignScenarios);

    EECampaignFormManager::FUN_00675bb3()->mIsLearning = false;
    scenarios->SetFormOpenEvent(new EEUIECSSEFormOpen);
    scenarios->SetFormCloseEvent(new EEUIECSSEFormClose);
    if (gResource->GetString(kStringPleaseWait, text) == keseOK) {
        gUserInterfaceThread->FUN_00661db4(NULL);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, false);
    }
    gUserInterfaceThread->FUN_00661e5d(scenarios);
    return 0;
}

S32 EEUIECCCECancel::ProcessEvent(UIForm *, UIEntity *)
{
    gUserInterfaceThread->FUN_00661db4(NULL);
    return 0;
}
