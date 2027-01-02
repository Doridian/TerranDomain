// The events of the form that a campaign is chosen in (EEUIEPCE*). The original has them in "UI Events\", but the file's
// name isn't known.
#include "../lle/ErrorSystem.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EECampaignFormManager.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../common/Edition.h"
#endif

// The forms, their controls, and the texts (our names)
const U32 kFormPlayCampaign = 8;
const U32 kFormCampaignScenarios = 33;
const U32 kFormCustomCampaign = 34;
const U32 kDescriptionLabel = 2;
const U32 kCampaign1Button = 3;
const U32 kCampaign2Button = 4;
const U32 kCampaign3Button = 5;
const U32 kCampaign4Button = 6;
const S32 kStringNoCampaign = 0x1bd4;
const S32 kStringPleaseWait = 0x7c62;

// what the campaigns' archives say of them; the sixth isn't used
static UWideString DAT_00941318;                // the first four are the form's buttons: their descriptions
static UWideString DAT_00941300;
static UWideString DAT_009412e8;
static UWideString DAT_009412d0;
static UWideString DAT_009412b8;                // the learning campaign
static UWideString DAT_009412a0;
static UWideString DAT_00941288;                // and what they say about themselves
static UWideString DAT_00941270;
static UWideString DAT_00941258;
static UWideString DAT_00941240;
static UWideString DAT_00941228;
static UWideString DAT_00941210;

static void FUN_005d1aab(const UWideString &name, const UWideString &description,
                         const UWideString &civilization, bool isLearning);
static void FUN_005d1e10(const UWideString &name, UWideString &description, UWideString &civilization);

S32 EEUIEPCEBackToSinglePlayer::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetManager()->Pop();
    FUN_00534f42();
    return 0;
}

S32 EEUIEPCECampaign1::ProcessEvent(UIForm *, UIEntity *)
{
    FUN_005d1aab(DAT_00913b48, DAT_00941318, DAT_00941288, false);
    return 0;
}

static void FUN_005d1aab(const UWideString &name, const UWideString &description,
                         const UWideString &civilization, bool isLearning)
{
    UWideString text;
    UIForm *form = gUIManager->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();

    manager->mCampaignName = name;
    manager->mDescription = description;
    manager->mIsLearning = isLearning;
    manager->mRequiredCivilization = civilization;

    UIEvent *event = new EEUIECSSEFormOpen;
    form->SetFormOpenEvent(event);
    event->Dereference();
    event = new EEUIECSSEFormClose;
    form->SetFormCloseEvent(event);
    event->Dereference();
    if (gResource->GetString(kStringPleaseWait, text) == keseOK) {
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, false);
        gUserInterfaceThread->FUN_00661e5d(form);
    } else
        gUserInterfaceThread->FUN_00661dcd(form);
}

S32 EEUIEPCECampaign2::ProcessEvent(UIForm *, UIEntity *)
{
    FUN_005d1aab(DAT_00913b30, DAT_00941300, DAT_00941270, false);
    return 0;
}

S32 EEUIEPCECampaign3::ProcessEvent(UIForm *, UIEntity *)
{
    FUN_005d1aab(DAT_00913b18, DAT_009412e8, DAT_00941258, false);
    return 0;
}

S32 EEUIEPCECampaign4::ProcessEvent(UIForm *, UIEntity *)
{
    FUN_005d1aab(DAT_00913b00, DAT_009412d0, DAT_00941240, false);
    return 0;
}

S32 EEUIEPCEMouseOver::ProcessEvent(UIForm *, UIEntity *entity)
{
    UWideString description;
    UITextLabel *label = (UITextLabel *)gUIManager->GetFormByID(kFormPlayCampaign)->GetControl(kDescriptionLabel);

    switch (((UIControl *)entity)->GetIndex()) {
    case kCampaign1Button:
        description = DAT_00941318;
        break;

    case kCampaign2Button:
        description = DAT_00941300;
        break;

    case kCampaign3Button:
        description = DAT_009412e8;
        break;

    case kCampaign4Button:
        description = DAT_009412d0;
        break;
    }
    label->DeleteArray();
    label->AppendText(description);
    return 0;
}

S32 EEUIEPCEFormOpen::ProcessEvent(UIForm *, UIEntity *)
{
    FUN_005d1e10(DAT_00913b48, DAT_00941318, DAT_00941288);
    FUN_005d1e10(DAT_00913b30, DAT_00941300, DAT_00941270);
    FUN_005d1e10(DAT_00913b18, DAT_009412e8, DAT_00941258);
#ifdef PORT
    if (!IsConquest())                          // The Art of Conquest has three
#endif
    FUN_005d1e10(DAT_00913b00, DAT_009412d0, DAT_00941240);

    UIForm *form = gUIManager->GetFormByID(kFormPlayCampaign);
    UIEvent *event = new EEUIEPCEMouseOver;

    form->GetControl(kCampaign1Button)->SetTriggerEvent(kTriggerMouseOver, event);
    event->Dereference();
    event = new EEUIEPCEMouseOver;
    form->GetControl(kCampaign2Button)->SetTriggerEvent(kTriggerMouseOver, event);
    event->Dereference();
    event = new EEUIEPCEMouseOver;
    form->GetControl(kCampaign3Button)->SetTriggerEvent(kTriggerMouseOver, event);
    event->Dereference();
#ifdef PORT
    if (IsConquest())
        return 0;
#endif
    event = new EEUIEPCEMouseOver;
    form->GetControl(kCampaign4Button)->SetTriggerEvent(kTriggerMouseOver, event);
    event->Dereference();
    return 0;
}

// Reads the campaign's archive
static void FUN_005d1e10(const UWideString &name, UWideString &description, UWideString &civilization)
{
    UWideString file;
    UWideString unused;
    UWideString unknown;
    UIForm *form = gUIManager->GetFormByID(kFormPlayCampaign);
    Class_00672a14 *campaign = &EECampaignFormManager::FUN_00675bb3()->mCampaign;

    {
        UWideString directory("Campaigns\\");

        file = directory + name + DAT_009196f8;
    }
    if (campaign->FUN_00672f9f(file, unknown, false)) {
        description = campaign->FUN_00672f86();
        civilization = campaign->FUN_00672f98();
    } else
        gResource->GetString(kStringNoCampaign, description);
}

S32 EEUIEPCECustomCampaign::ProcessEvent(UIForm *, UIEntity *)
{
    UIForm *form = gUIManager->GetFormByID(kFormCustomCampaign);

    form->SetFormOpenEvent(new EEUIECCCEFormOpen);
    form->SetFormCloseEvent(new EEUIECCCEFormClose);
    gUserInterfaceThread->FUN_00661dcd(form);
    return 0;
}

S32 EEUIEPCELearningCampaign::ProcessEvent(UIForm *, UIEntity *)
{
    FUN_005d1e10(DAT_00913ad0, DAT_009412b8, DAT_00941228);
    FUN_005d1aab(DAT_00913ad0, DAT_009412b8, DAT_00941228, true);
    return 0;
}
