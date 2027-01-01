// EEUIECampaignEditorEvents.cpp, "UI Events\": the form of the campaign editor.
#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIFileComboBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EECampaignEditorBehavior.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EmpireEarth.h"

// The form's controls and groups, and the texts (our names). Of what a campaign says of itself there are two controls:
// one to change it, and a label for those who don't know the password.
const U32 kNameEdit = 2;
const U32 kAuthorNameEdit = 3;
const U32 kAuthorEmailEdit = 7;
const U32 kCampaignList = 10;
const U32 kDescriptionEdit = 11;
const U32 kScenarioList = 14;                       // those that aren't in the campaign
const U32 kFileList = 15;
const U32 kAuthorNameLabel = 25;
const U32 kAuthorEmailLabel = 26;
const U32 kDescriptionLabel = 27;
const U32 kPasswordEdit = 35;
const U32 kCampaignScenarioList = 40;
const U32 kPictureBox = 44;
const U32 kPictureLabel = 45;
const U32 kCivilizationEdit = 47;
const U32 kCivilizationLabel = 48;
const U32 kGroupLocked = 1;
const U32 kGroupUnlocked = 2;
const S32 kStringSaveBeforeNew = 0x1bf3;
const S32 kStringSaveBeforeOther = 0x1bf9;
const S32 kStringSaveBeforeLeaving = 0x1bfa;
const S32 kStringNoCampaignChosen = 0x1c28;
const S32 kStringDelete = 0x271d;
const S32 kStringNoPicture = 0x4e29;
const S32 kStringPleaseWait = 0x7c62;

static EECampaignEditorBehavior DAT_00941028;

class EEUIECECampaignSaveContinued : public UIEvent {
public:
    EEUIECECampaignSaveContinued(UIForm *form) : mForm(form) {}
    virtual ~EEUIECECampaignSaveContinued() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    UIForm *mForm;                                  // c (our name)
};

ASSERT_SIZE(EEUIECECampaignSaveContinued, 0x10);

static S32 FUN_005bfad2(UIForm *form);
static bool FUN_005bfc5f(UIForm *form);
static void FUN_005bfdbd(UPTR form);
static void FUN_005bfdc8(UIForm *form);
static void FUN_005bfe2a(UPTR form);
static S32 FUN_005bfe35(UIForm *form);
static void FUN_005c0037(UPTR form);
static void FUN_005c0042(UIForm *form);
static void FUN_005c00c3(UPTR form);
static void FUN_005c00ea(UPTR form);
static void FUN_005c016b(UPTR form);
static void FUN_005c0186(UPTR form);
static bool FUN_005c019f(UIForm *form, S32 places);
static void FUN_005c0206(UPTR form);
static S32 FUN_005c0211(UIForm *form);
static bool FUN_005c02a1(UIForm *form, UWideString &file);
static bool FUN_005c0312(UIForm *form, UWideString &error);
static void FUN_005c0357(UPTR form);
static bool FUN_005c03c3(UIForm *form, UWideString &scenario);
static bool FUN_005c043a(UIForm *form, UWideString &scenario);
static bool FUN_005c04a0(UIForm *form);
static void FUN_005c0593(UIForm *form);
static void FUN_005c070a(UIForm *form);
static void FUN_005c076e(UIForm *form);
static void FUN_005c0791(UIForm *form, const UWideString &authorEmail);
static void FUN_005c07f9(UIForm *form, const UWideString &authorName);
static bool FUN_005c0861(UIForm *form, UWideString &authorEmail);
static bool FUN_005c08a3(UIForm *form, UWideString &authorName);
static bool FUN_005c08e5(UIForm *form, UWideString &description);
static bool FUN_005c0937(UIForm *form, UWideString &name);
static bool FUN_005c0990(UIForm *form, UWideString &password);
static bool FUN_005c09ce(UIForm *form, UWideString &civilization);
static bool FUN_005c0a0c(UIForm *form, UWideString &picture);
static void FUN_005c0a77(UIForm *form, const UWideString &picture);
static void FUN_005c0bc1(UIForm *form, const UWideString &civilization);
static void FUN_005c0c53(UIForm *form, const UWideString &name);
static void FUN_005c0cb2(UIForm *form, const UWideString &description);
static void FUN_005c0d3e(UIForm *form, const UWideString &password);
static void FUN_005c0d76(UIForm *form);
static void FUN_005c0e14(UIForm *form);
static void FUN_005c0eb2(UIForm *form);
static void FUN_005c0f59(UIForm *form);

static void FUN_004cb7f7(UPTR)
{
    gUserInterfaceThread->FUN_00661db4(NULL);
}

S32 EEUIECEOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UString extension(".jpg");
    FSFileSpec directory;
    FSPath *path = new FSPath;
    UIFileComboBox *pictures = (UIFileComboBox *)form->GetControl(kPictureBox);

    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
    path->AddDirectory(directory, true);
    gResource->GetString(kStringNoPicture, text);
    pictures->AddValidExtension(extension);
    extension.ToUpper();
    pictures->AddValidExtension(extension);
    pictures->SetSearchPaths(path);
    pictures->CreateEntries(1);
    pictures->InsertLine(text, 0);
    pictures->SetCurrentSelection(0);
    path->Dereference();
    DAT_00941028.FUN_0067483e();

    S32 result = FUN_005c0211(form);

    FUN_005c0593(form);
    return result;
}

S32 EEUIECEAddScenario::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString scenario;
    S32 result = 1;

    if (FUN_005c03c3(form, scenario) && DAT_00941028.FUN_00674264(scenario)) {
        FUN_005c0e14(form);
        FUN_005c0f59(form);
        FUN_005c0eb2(form);
        result = 0;
    }
    return result;
}

S32 EEUIECERemoveScenario::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString scenario;
    S32 result = 1;

    if (FUN_005c043a(form, scenario) && DAT_00941028.FUN_00674fe3(scenario)) {
        FUN_005c0e14(form);
        FUN_005c0f59(form);
        FUN_005c0eb2(form);
        result = 0;
    }
    return result;
}

S32 EEUIECEMoveScenarioUp::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString scenario;
    S32 result = 1;

    if (FUN_005c043a(form, scenario) && DAT_00941028.FUN_00674319(scenario, -1) && FUN_005c019f(form, -1)) {
#ifdef PORT
        FUN_005c0f59(form);                     // only what has changed: the rest may have been typed
#else
        FUN_005c0593(form);
#endif
        result = 0;
    }
    return result;
}

S32 EEUIECEMoveScenarioDown::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString scenario;
    S32 result = 1;

    if (FUN_005c043a(form, scenario) && DAT_00941028.FUN_00674319(scenario, 1) && FUN_005c019f(form, 1)) {
#ifdef PORT
        FUN_005c0f59(form);
#else
        FUN_005c0593(form);
#endif
        result = 0;
    }
    return result;
}

S32 EEUIECECampaignSave::ProcessEvent(UIForm *form, UIEntity *)
{
    FUN_005bfad2(form);
    return 0;
}

// tells the player to wait; the event after that saves the campaign
static S32 FUN_005bfad2(UIForm *form)
{
    UWideString text;

    gResource->GetString(kStringPleaseWait, text);
    gUIManager->FUN_0065c6a9(text, 1, 0, NULL, false);
    gUserInterfaceThread->FUN_00661cf8(new EEUIECECampaignSaveContinued(form), NULL);
    return 0;
}

S32 EEUIECECampaignSaveContinued::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString error;

    if (FUN_005c04a0(mForm)) {
        if (!DAT_00941028.FUN_006750c4(error)) {
            gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cb7f7, true);
            return 0;
        }
        FUN_005c0d76(mForm);
    }
    FUN_005c0593(mForm);
    FUN_004cb7f7(0);
    return 0;
}

S32 EEUIECECampaignSelected::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    S32 result;

    if (FUN_005bfc5f(form) == true) {
        gResource->GetString(kStringSaveBeforeOther, text);
        gUIManager->FUN_0065c6e5(text, 1, (UPTR)form, FUN_005bfdbd, FUN_005bfe2a);
        result = 0;
    } else
        result = FUN_005bfe35(form);
    return result;
}

// whether there's something to save
static bool FUN_005bfc5f(UIForm *form)
{
    if (DAT_00941028.FUN_00674737() == true) {
        if (DAT_00941028.GetIsChanged() == true
            || UWideString(((UIEditBox *)form->GetControl(kNameEdit))->GetText(0)) != DAT_00941028.FUN_0067480d()
            || UWideString(((UIEditBox *)form->GetControl(kAuthorNameEdit))->GetLine(0)) != DAT_00941028.FUN_006747d9()
            || UWideString(((UIEditBox *)form->GetControl(kAuthorEmailEdit))->GetLine(0)) != DAT_00941028.FUN_006747bf()
            || UWideString(((UIEditBox *)form->GetControl(kPasswordEdit))->GetLine(0)) != DAT_00941028.GetPassword())
            return true;
    }
    return false;
}

#ifdef PORT
// Saves it at once, and says whether it's saved. The original only asks for it, and goes on before it's done.
static bool SaveNow(UIForm *form)
{
    UWideString error;

    if (!FUN_005c04a0(form))
        return false;
    if (!DAT_00941028.FUN_006750c4(error)) {
        gUIManager->FUN_0065c6a9(error, 1, 0, NULL, true);
        return false;
    }
    return true;
}
#endif

static void FUN_005bfdbd(UPTR form)
{
    FUN_005bfdc8((UIForm *)form);
}

static void FUN_005bfdc8(UIForm *form)
{
#ifdef PORT
    UWideString file;
    UWideString error;

    if (!FUN_005c02a1(form, file) || !SaveNow(form))
        return;
    if (DAT_00941028.FUN_00675108(file, error))
        FUN_005c0d3e(form, "");
    else
        gUIManager->FUN_0065c6a9(error, 1, 0, NULL, true);
    FUN_005c0593(form);
#else
    UIListBox<UWideString> *campaigns = (UIListBox<UWideString> *)form->GetControl(kCampaignList);
    U32 count = campaigns->GetLineCount();
    U32 selected;

    if (FUN_005bfad2(form) == 0) {
        if (count < campaigns->GetLineCount() && campaigns->GetCurrentSelection(selected) == 0)
            campaigns->ChangeSelectionIndex(selected + 1, false, false);
        FUN_005bfe35(form);
    }
#endif
}

static void FUN_005bfe2a(UPTR form)
{
    FUN_005bfe35((UIForm *)form);
}

// loads the campaign that is selected
static S32 FUN_005bfe35(UIForm *form)
{
    UWideString error;
    UWideString file;
    S32 result = 3;

    if (FUN_005c02a1(form, file)) {
        if (DAT_00941028.FUN_00675108(file, error)) {
            FUN_005c0d3e(form, "");
            FUN_005c0593(form);
            result = 0;
        } else {
            ((EEUIManager *)form->GetManager())->FUN_0065c6a9(error, 1, 0, NULL, true);
            FUN_005c0211(form);
        }
    }
    return result;
}

S32 EEUIECEPasswordEntered::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString password;

    if (FUN_005c0990(form, password)) {
        FUN_005c04a0(form);
        DAT_00941028.FUN_006751d0(password);
        FUN_005c0593(form);
    }
    return 3;
}

S32 EEUIECECampaignDelete::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString file;

    if (FUN_005c02a1(form, file)) {
        gResource->GetString(kStringDelete, text);
        gUIManager->FUN_0065c6e5(text, 1, (UPTR)form, FUN_005c0357, NULL);
    } else {
        gResource->GetString(kStringNoCampaignChosen, file);
        gUIManager->FUN_0065c6a9(file, 1, 0, NULL, true);
    }
    return 0;
}

S32 EEUIECECampaignNew::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    S32 result;

    if (FUN_005bfc5f(form) == true) {
        gResource->GetString(kStringSaveBeforeNew, text);
        gUIManager->FUN_0065c6e5(text, 1, (UPTR)form, FUN_005c0037, FUN_005c0206);
        result = 0;
    } else
        result = FUN_005c0211(form);
    return result;
}

static void FUN_005c0037(UPTR form)
{
    FUN_005c0042((UIForm *)form);
}

static void FUN_005c0042(UIForm *form)
{
#ifdef PORT
    if (SaveNow(form)) {
        FUN_005c0211(form);
        FUN_005c0593(form);
    }
#else
    if (FUN_005bfad2(form) == 0)
        FUN_005c0211(form);
#endif
}

S32 EEUIECEMainScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    if (FUN_005bfc5f(form) == true) {
        gResource->GetString(kStringSaveBeforeLeaving, text);
        ((EEUIManager *)form->GetManager())->FUN_0065c6e5(text, 1, (UPTR)form, FUN_005c00ea, FUN_005c00c3);
    } else
        FUN_005c00c3((UPTR)form);
    return 0;
}

static void FUN_005c00c3(UPTR)
{
    UWideString unused;

    gUserInterfaceThread->FUN_00661db4(NULL);
}

static void FUN_005c00ea(UPTR form)
{
    if (FUN_005bfad2((UIForm *)form) == 0)
        FUN_005c00c3(form);
}

S32 EEUIECEScenarioEditorOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    if (FUN_005bfc5f(form) == true) {
        gResource->GetString(kStringSaveBeforeLeaving, text);
        ((EEUIManager *)form->GetManager())->FUN_0065c6e5(text, 1, (UPTR)form, FUN_005c0186, FUN_005c016b);
    } else
        FUN_005c016b((UPTR)form);
    return 0;
}

static void FUN_005c016b(UPTR form)
{
    EEUIManager *manager = (EEUIManager *)((UIForm *)form)->GetManager();

    manager->FUN_0065b9f5();
    manager->FUN_0065c75d();
}

static void FUN_005c0186(UPTR form)
{
    if (FUN_005bfad2((UIForm *)form) == 0)
        FUN_005c016b(form);
}

// selects another of the campaign's scenarios
static bool FUN_005c019f(UIForm *form, S32 places)
{
    U32 index = 0;
    bool result = false;
    UIListBox<UWideString> *scenarios = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kCampaignScenarioList));

    if (scenarios != NULL && scenarios->GetCurrentSelection(index) == 0 && (S32)(places + index) >= 0) {
        scenarios->ChangeSelectionIndex(places + index, false, true);
        result = true;
    }
    return result;
}

static void FUN_005c0206(UPTR form)
{
    FUN_005c0211((UIForm *)form);
}

static S32 FUN_005c0211(UIForm *form)
{
    UWideString unused;
    S32 result = DAT_00941028.FUN_0067446a();

    if (result == keseOK) {
        UIListBox<UWideString> *campaigns = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kCampaignList));

        if (campaigns != NULL) {
            campaigns->ClearSelection();
            FUN_005c0d3e(form, "");
            FUN_005c0593(form);
        } else
            result = 3;
    }
    return result;
}

static bool FUN_005c02a1(UIForm *form, UWideString &file)
{
    bool result = false;
    U32 index;
    UIListBox<UWideString> *campaigns = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kCampaignList));

    if (campaigns != NULL && campaigns->GetCurrentSelection(index) == 0) {
        file = (const char *)campaigns->GetData(index);
        file += DAT_009196f8;
        result = true;
    }
    return result;
}

static bool FUN_005c0312(UIForm *form, UWideString &error)
{
    UWideString file;
    bool result = false;

    if (FUN_005c02a1(form, file))
        result = DAT_00941028.FUN_0067458a(file, error);
    return result;
}

static void FUN_005c0357(UPTR argument)
{
    UIForm *form = (UIForm *)argument;
    UWideString error;

    if (FUN_005c0312(form, error)) {
        FUN_005c0593(form);
        if (FUN_005bfe35(form) == 3) {
            DAT_00941028.FUN_0067446a();
            FUN_005c0593(form);
        }
    } else
        gUIManager->FUN_0065c6a9(error, 1, 0, NULL, true);
}

static bool FUN_005c03c3(UIForm *form, UWideString &scenario)
{
    U32 index = 0;
    bool result = false;
    UIListBox<UWideString> *scenarios = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kScenarioList));

    if (scenarios != NULL && scenarios->GetCurrentSelection(index) == 0) {
        scenario = scenarios->GetData(index);
        if (scenario != "")
            result = true;
    }
    return result;
}

static bool FUN_005c043a(UIForm *form, UWideString &scenario)
{
    U32 index = 0;
    bool result = false;
    UIListBox<UWideString> *scenarios = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kCampaignScenarioList));

    if (scenarios != NULL && scenarios->GetCurrentSelection(index) == 0) {
        scenario = scenarios->GetData(index);
        result = true;
    }
    return result;
}

// the campaign gets what was typed
static bool FUN_005c04a0(UIForm *form)
{
    UWideString text;
    bool result = false;

    if (FUN_005c0937(form, text)) {
        DAT_00941028.FUN_006751c1(text);
        if (FUN_005c08e5(form, text)) {
            DAT_00941028.FUN_006751b2(text);
            if (FUN_005c08a3(form, text)) {
                DAT_00941028.FUN_00675194(text);
                if (FUN_005c0861(form, text)) {
                    DAT_00941028.FUN_00675185(text);
                    if (FUN_005c0990(form, text)) {
                        DAT_00941028.FUN_006751d0(text);
                        if (FUN_005c09ce(form, text)) {
                            DAT_00941028.FUN_006751ee(text);
                            if (FUN_005c0a0c(form, text)) {
                                DAT_00941028.FUN_006751a3(text);
                                result = true;
                            }
                        }
                    }
                }
            }
        }
    }
    return result;
}

// and the form what the campaign has
static void FUN_005c0593(UIForm *form)
{
    std::vector<UWideString> unused;
    UWideString authorName;
    UWideString authorEmail;
    UWideString description;
    UWideString name;
    UWideString picture;
    UWideString civilization;

    name = DAT_00941028.FUN_0067480d();
    FUN_005c0c53(form, name);
    authorName = DAT_00941028.FUN_006747d9();
    FUN_005c07f9(form, authorName);
    authorEmail = DAT_00941028.FUN_006747bf();
    FUN_005c0791(form, authorEmail);
    picture = DAT_00941028.FUN_0067479a();
    FUN_005c0a77(form, picture);
    civilization = DAT_00941028.FUN_006747a2();
    FUN_005c0bc1(form, civilization);
    description = DAT_00941028.FUN_006747f3();
    FUN_005c0cb2(form, description);
    FUN_005c0d76(form);
    FUN_005c0e14(form);
    FUN_005c0f59(form);
    FUN_005c0eb2(form);
    FUN_005c070a(form);
}

// only who knows the password may change something
static void FUN_005c070a(UIForm *form)
{
    UWideString unused1;
    UWideString unused2;

    form->GetEntityGroup(kGroupUnlocked)->Disable();
    form->GetEntityGroup(kGroupLocked)->Enable();
    if (!DAT_00941028.FUN_00674737())
        FUN_005c076e(form);
}

static void FUN_005c076e(UIForm *form)
{
    form->GetEntityGroup(kGroupLocked)->Disable();
    form->GetEntityGroup(kGroupUnlocked)->Enable();
}

static void FUN_005c0791(UIForm *form, const UWideString &authorEmail)
{
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kAuthorEmailEdit));
    if (edit != NULL)
        edit->SetText(authorEmail);

    UITextLabel *label = dynamic_cast<UITextLabel *>(form->GetControl(kAuthorEmailLabel));
    if (label != NULL)
        label->SetText(authorEmail);
}

static void FUN_005c07f9(UIForm *form, const UWideString &authorName)
{
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kAuthorNameEdit));
    if (edit != NULL)
        edit->SetText(authorName);

    UITextLabel *label = dynamic_cast<UITextLabel *>(form->GetControl(kAuthorNameLabel));
    if (label != NULL)
        label->SetText(authorName);
}

static bool FUN_005c0861(UIForm *form, UWideString &authorEmail)
{
    bool result = false;
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kAuthorEmailEdit));

    if (edit != NULL) {
        authorEmail = edit->GetLine(0);
        result = true;
    }
    return result;
}

static bool FUN_005c08a3(UIForm *form, UWideString &authorName)
{
    bool result = false;
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kAuthorNameEdit));

    if (edit != NULL) {
        authorName = edit->GetLine(0);
        result = true;
    }
    return result;
}

static bool FUN_005c08e5(UIForm *form, UWideString &description)
{
    UWideString unused;
    bool result = false;
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kDescriptionEdit));

    if (edit != NULL) {
        edit->GetAllText(description);
        result = true;
    }
    return result;
}

static bool FUN_005c0937(UIForm *form, UWideString &name)
{
    UWideString unused;
    bool result = false;
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kNameEdit));

    if (edit != NULL) {
        name = edit->GetLine(0);
        result = true;
    }
    return result;
}

static bool FUN_005c0990(UIForm *form, UWideString &password)
{
    bool result = false;
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kPasswordEdit));

    if (edit != NULL) {
        edit->GetAllText(password);
        result = true;
    }
    return result;
}

static bool FUN_005c09ce(UIForm *form, UWideString &civilization)
{
    bool result = false;
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kCivilizationEdit));

    if (edit != NULL) {
        edit->GetAllText(civilization);
        result = true;
    }
    return result;
}

static bool FUN_005c0a0c(UIForm *form, UWideString &picture)
{
    bool result = false;
    UIFileComboBox *pictures = dynamic_cast<UIFileComboBox *>(form->GetControl(kPictureBox));

    if (pictures != NULL) {
        U32 index = pictures->GetSelection();

        if (index != (U32)-1)
            picture = pictures->GetListBox()->GetData(index);
        else
            picture = "";
        result = true;
    }
    return result;
}

static void FUN_005c0a77(UIForm *form, const UWideString &picture)
{
    UWideString text;
    bool isFound = false;
    UIFileComboBox *pictures = dynamic_cast<UIFileComboBox *>(form->GetControl(kPictureBox));

    if (pictures != NULL) {
        const UILBString *list = pictures->GetListBox();

        for (U32 i = 0; i < list->GetLineCount(); i++) {
            if (list->GetData(i).EqualsIgnoreCase(picture)) {
                isFound = true;
                pictures->SetCurrentSelection(i);
                break;
            }
        }
        if (!isFound) {
            gResource->GetString(kStringNoPicture, text);
            pictures->CreateEntries(1);
            pictures->InsertLine(text, 0);
            pictures->SetCurrentSelection(0);
        }
    }

    UITextLabel *label = dynamic_cast<UITextLabel *>(form->GetControl(kPictureLabel));
    if (label != NULL) {
        if (isFound)
            label->SetText(picture);
        else
            label->SetText(UWideString(""));
    }
}

static void FUN_005c0bc1(UIForm *form, const UWideString &civilization)
{
    UWideString text;

    FUN_00662f26(civilization, text);

    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kCivilizationEdit));
    if (edit != NULL)
        edit->SetText(text);

    UITextLabel *label = dynamic_cast<UITextLabel *>(form->GetControl(kCivilizationLabel));
    if (label != NULL)
        label->SetText(text);
}

static void FUN_005c0c53(UIForm *form, const UWideString &name)
{
    UWideString text;
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kNameEdit));

    if (edit != NULL) {
        FUN_00662f26(name, text);
        edit->SetText(text);
    }
}

static void FUN_005c0cb2(UIForm *form, const UWideString &description)
{
    UWideString text;

    FUN_00662f26(description, text);

    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kDescriptionEdit));
    if (edit != NULL)
        edit->SetText(text);

    UITextLabel *label = dynamic_cast<UITextLabel *>(form->GetControl(kDescriptionLabel));
    if (label != NULL)
        label->SetText(text);
}

static void FUN_005c0d3e(UIForm *form, const UWideString &password)
{
    UIEditBox *edit = dynamic_cast<UIEditBox *>(form->GetControl(kPasswordEdit));

    if (edit != NULL)
        edit->SetText(password);
}

static void FUN_005c0d76(UIForm *form)
{
    std::vector<UWideString> names;
    bool isSelected = false;
    U32 index;

    DAT_00941028.FUN_00674711(names);

    UIListBox<UWideString> *campaigns = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kCampaignList));

    if (campaigns != NULL) {
        if (campaigns->GetCurrentSelection(index) == 0)
            isSelected = true;
        campaigns->DeleteAllEntries();
        campaigns->AppendStringArray(names);
        if (isSelected)
            campaigns->ChangeSelectionIndex(index, false, true);
    }
}

static void FUN_005c0e14(UIForm *form)
{
    std::vector<UWideString> names;
    bool isSelected = false;
    U32 index;

    DAT_00941028.FUN_00674724(names);

    UIListBox<UWideString> *scenarios = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kScenarioList));

    if (scenarios != NULL) {
        if (scenarios->GetCurrentSelection(index) == 0)
            isSelected = true;
        scenarios->DeleteAllEntries();
        scenarios->AppendStringArray(names);
        if (isSelected)
            scenarios->ChangeSelectionIndex(index, false, true);
    }
}

static void FUN_005c0eb2(UIForm *form)
{
    UWideString missing;
    std::vector<UWideString> names;
    bool isComplete = DAT_00941028.FUN_00674827(names, missing);
    UIListBox<UWideString> *files = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kFileList));

    if (files != NULL) {
        files->DeleteAllEntries();
        files->AppendStringArray(names);
    }
    if (!isComplete)
        ((EEUIManager *)form->GetManager())->FUN_0065c6a9(missing, 1, 0, NULL, true);
}

static void FUN_005c0f59(UIForm *form)
{
    std::vector<UWideString> names;
    UWideString unused;
    bool isSelected = false;
    U32 index;

    DAT_00941028.FUN_006747aa(names);

    UIListBox<UWideString> *scenarios = dynamic_cast<UIListBox<UWideString> *>(form->GetControl(kCampaignScenarioList));

    if (scenarios != NULL) {
        if (scenarios->GetCurrentSelection(index) == 0)
            isSelected = true;
        scenarios->DeleteAllEntries();
        scenarios->AppendStringArray(names);
        if (isSelected)
            scenarios->ChangeSelectionIndex(index, false, true);
    }
}
