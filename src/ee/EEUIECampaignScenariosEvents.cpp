// The events of the form that a campaign's scenario is chosen in (EEUIECSSE*). The original has them in "UI Events\",
// but the file's name isn't known.
#include "../lle/ErrorSystem.h"
#include "../lle/FSArchive.h"
#include "../lle/FSPath.h"
#include "../lle/TSLocks.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIListBox.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "Class_00675e7f.h"
#include "EECampaignFormManager.h"
#include "EEGameOptions.h"
#include "EEPSaveGameHeader.h"
#include "EESoundObject.h"
#include "EEUIBMapBackground.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUISCIFormManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

#include <algorithm>
#include <vector>

// The forms, their controls, and the texts (our names)
const U32 kFormScenarioIntro = 19;
const U32 kFormCampaignScenarios = 33;
const U32 kScenarioList = 2;
const U32 kDescriptionLabel = 4;
const U32 kDifficultyLabel = 5;
const U32 kDifficultyList = 6;
const U32 kStartButton = 7;
const U32 kBackButton = 8;
const U32 kCampaignList = 9;
const U32 kProgressLabel = 10;
const U32 kPictureBackground = (U32)-2;
const S32 kStringNoDescription = 0x1bd4;
const S32 kStringNoScenario = 0x1bf0;
const S32 kStringProgress = 0x7c3d;
const S32 kStringFinished = 0x7c3e;
const S32 kStringIsFinished = 0x7c3f;           // behind the name of a scenario that is

static const S32 DAT_008308a0[] = { 0x763d, 0x7628, 0x763e };   // the levels of difficulty

static UString DAT_00941118("default");         // the player whose scenarios are finished

static void FUN_005c11b7(U32 number, bool isOpening);
static void FUN_005c1a28(UWideString &text);
static void FUN_005c1a82(std::vector<UWideString> &finished);
static void FUN_005c1bcd();

static void FUN_004cb7f7(U32)
{
    gUserInterfaceThread->FUN_00661db4(NULL);
}

S32 EEUIECSSEFormOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    UIForm *scenarios = form->GetManager()->GetFormByID(kFormCampaignScenarios);
    U32 number = EECampaignFormManager::FUN_00675bfd(EECampaignFormManager::FUN_00675bb3()->mUnknownc8);

    scenarios->GetControl(kDifficultyList)->SetDisplayMode(kDisplayShown);
    scenarios->GetControl(kDifficultyLabel)->SetDisplayMode(kDisplayShown);

    UIEvent *event = new EEUIECSSESelectCampaign;
    scenarios->GetControl(kCampaignList)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIECSSESelectScenario;
    scenarios->GetControl(kScenarioList)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIECSSESelectDifficultyLevel;
    scenarios->GetControl(kDifficultyList)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIECSSEStartScenario;
    scenarios->GetControl(kStartButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    event = new EEUIECSSEBack;
    scenarios->GetControl(kBackButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    FUN_005c11b7(number, true);
    return 0;
}

// Fills the form for the campaign that is chosen: its picture, and of its scenarios those that are finished and the next
// one, of the learning campaign all. number: the archive's has to be that; 1: any's
static void FUN_005c11b7(U32 number, bool isOpening)
{
    Class_00675e7f progress;
    std::vector<UWideString> finished;
    std::vector<UWideString> all;
    FSArchive archive;
    UWideString suffix;
    UWideString file;
    UWideString picture;
    UWideString text;
    UWideString format;
    UWideString error;
    UString pictureFile;
    GERectangle textureRectangle;
    GETextureDescription description;

    description.mPixelDepth = 16;
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mHasAlpha = true;
    description.mCreateMIPMaps = true;

    UILayoutUtility layout;
    FSFileSpec *archiveFile = NULL;
    FSFileSpec *found = NULL;
    bool isRight = true;
    UIForm *form = gUIManager->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    UITextLabel *progressLabel = (UITextLabel *)form->GetControl(kProgressLabel);
    Class_00672a14 *campaign = &manager->mCampaign;
    U32 i;

    FUN_00534f42();

    UIListBox<UWideString> *list = (UIListBox<UWideString> *)form->GetControl(kScenarioList);

    list->DeleteAllEntries();

    UIComboBox *difficulty = (UIComboBox *)form->GetControl(kDifficultyList);

    difficulty->DeleteAllEntries();
    for (i = 0; i < 3; i++) {
        gResource->GetString(DAT_008308a0[i], format);
        difficulty->AppendLine(format);
    }

    UIBackground *background = form->GetBackgroundByID(kPictureBackground);

    if (background != NULL)
        form->RemoveBackground(background);
    {
        UWideString directory("Campaigns\\");

        file = directory + manager->mUnknownc8 + DAT_009196f8;
    }
    if (campaign->FUN_00672f9f(file, error, false)) {
        if (number != 0) {
            manager->FUN_00675ca2();
            if (number != 1 && number != manager->mUnknown108)
                isRight = false;
        }

        S32 result = DAT_0091978c->FindFile(UString(file), archiveFile);

        if (result == keseOK && isRight) {
            archive.SetArchive(*archiveFile);
            DAT_0091978c->AddArchive(archive, true);
            FUN_00535c70();
            if (isOpening) {
                picture = campaign->FUN_00672f82();
                {
                    UWideString directory("Scenarios\\");

                    pictureFile = UString(directory + DAT_00913ab8 + picture);
                }
                if (DAT_0091978c->FindFile(pictureFile, found) == keseOK) {
                    form->LockDrawBackground();

                    UIBackground *map = new EEUIBMapBackground(kPictureBackground, pictureFile, description,
                                                               textureRectangle, layout, form, 2, 0, 0, true);

                    map->Open();
                    form->UnlockDrawBackground();
                    delete found;
                }
            }
            all = campaign->FUN_00672f8e();
            finished.clear();
            manager->FUN_00675ca2();
            result = progress.FUN_0067650f(UWideString(DAT_00941118), manager->mUnknownc8, manager->GetUnknown108(), false);
            if (result == keseOK)
                progress.FUN_00675f19(finished);
            FUN_005c1a28(suffix);
            if (!manager->mUnknown10c) {
                for (i = 0; i <= finished.size(); i++) {
                    if (i < all.size()) {
                        if (i < finished.size()) {
                            std::vector<UWideString>::iterator at;

                            at = std::find(all.begin(), all.end(), finished[i]);
                            if (at != all.end())
                                list->AppendLine(all[i] + suffix);
                        } else {
                            list->AppendLine(all[i]);
                            break;
                        }
                    }
                }
                if (finished.size() != 0) {
                    if (finished.size() == all.size())
                        gResource->GetString(kStringFinished, text);
                    else {
                        gResource->GetString(kStringProgress, format);
                        sprintf(text, format, finished.size(), all.size());
                    }
                    progressLabel->SetDisplayMode(kDisplayShown);
                    progressLabel->DeleteArray();
                    progressLabel->AppendText(text);
                } else
                    progressLabel->SetDisplayMode(kDisplayHidden);
            } else {
                for (i = 0; i < all.size(); i++) {
                    std::vector<UWideString>::iterator at = std::find(finished.begin(), finished.end(), all[i]);

                    if (at == finished.end())
                        list->AppendLine(all[i]);
                    else
                        list->AppendLine(all[i] + suffix);
                }
                progressLabel->SetDisplayMode(kDisplayHidden);
            }
            FUN_005c1a82(finished);
            FUN_005c1bcd();
        } else {
            gResource->GetString(kStringNoScenario, error);
            error = error + "\n\"" + file + "\"";
            gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cb7f7, true);
        }
        delete archiveFile;
    } else {
        error = error + "\n\"" + file + "\"";
        gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cb7f7, true);
    }
}

static void FUN_005c1a28(UWideString &text)
{
    gResource->GetString(kStringIsFinished, text);

    UWideString space(" ");

    text = space + text;
}

// Chooses the first scenario that isn't finished, or the last one
static void FUN_005c1a82(std::vector<UWideString> &finished)
{
    UWideString line;
    UWideString suffix;
    UIForm *form = gUIManager->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)form->GetControl(kScenarioList);
    U32 count = list->GetLineCount();

    if (manager->mUnknown10c) {
        FUN_005c1a28(suffix);
        for (U32 i = 0; i < list->GetLineCount(); i++) {
            count = i + 1;
            line = list->GetDataArray()[i];
            line = line.GetIndexedSubstring(0, line.Find(suffix) - 1);

            std::vector<UWideString>::iterator at = std::find(finished.begin(), finished.end(), line);

            if (at == finished.end())
                break;
        }
    }
    list->ChangeSelectionIndex(count != 0 ? count - 1 : 0, true, false);
}

static void FUN_005c1bcd()
{
    ((UIComboBox *)gUIManager->GetFormByID(kFormCampaignScenarios)->GetControl(kDifficultyList))
        ->SetCurrentSelection(DAT_009193f0);
}

S32 EEUIECSSESelectCampaign::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString name;
    U32 index = 0;
    UIForm *scenarios = form->GetManager()->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)scenarios->GetControl(kCampaignList);

    list->GetCurrentSelection(index);
    name = list->GetData(index);
    manager->mUnknownc8 = name;
    FUN_005c11b7(0, false);
    return 0;
}

S32 EEUIECSSESelectScenario::ProcessEvent(UIForm *form, UIEntity *)
{
    EEPSaveGameHeader header;
    EESMMediaStrings media;
    UWideString suffix;
    UWideString name;
    UWideString description;
    FSFileSpec *file = NULL;
    U32 index = 0;
    UIForm *scenarios = form->GetManager()->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)scenarios->GetControl(kScenarioList);

    list->GetCurrentSelection(index);
    if (list->GetLineCount() > 0) {
        FUN_005c1a28(suffix);
        name = list->GetData(index);
        name = name.GetIndexedSubstring(0, name.Find(suffix) - 1);

        S32 result;

        {
            UWideString directory("Scenarios\\");

            result = DAT_0091978c->FindFile(UString(directory + DAT_00913ab8 + name + DAT_00919718), file);
        }
        if (result == keseOK) {
            if (header.FUN_0053f60a(file) == keseOK) {
                media = header.mMedia;
                description = manager->mTitle;
                if (description.GetLength() == 0)
                    gResource->GetString(kStringNoDescription, description);

                UITextLabel *label = (UITextLabel *)scenarios->GetControl(kDescriptionLabel);

                label->DeleteArray();
                label->AppendText(description);
                manager->mUnknowndc = name;
            }
        }
    }
    delete file;
    return 0;
}

S32 EEUIECSSESelectDifficultyLevel::ProcessEvent(UIForm *, UIEntity *)
{
    UIForm *form = gUIManager->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    U32 difficulty = ((UIComboBox *)form->GetControl(kDifficultyList))->GetSelection();

    manager->mDifficultyLevel = difficulty;
    EEGameOptions::DAT_00918eac.mDifficultyLevel = DAT_009193f0 = difficulty;
    EEGameOptions::DAT_0091881c.mLock->WriteLock();
    EEGameOptions::DAT_0091881c.mDifficultyLevel = difficulty;
    EEGameOptions::DAT_0091881c.mLock->WriteUnlock();
    DAT_00918ea8.FUN_0052bc48(EEGameOptions::DAT_0091881c);
    return 0;
}

S32 EEUIECSSEStartScenario::ProcessEvent(UIForm *form, UIEntity *)
{
    EEPSaveGameHeader header;
    EESMMediaStrings media;
    UWideString suffix;
    UWideString name;
    UWideString error;
    FSFileSpec *file = NULL;
    U32 index = 0;
    UIForm *scenarios = form->GetManager()->GetFormByID(kFormCampaignScenarios);
    UIForm *introduction = form->GetManager()->GetFormByID(kFormScenarioIntro);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    EEUISCIFormManager *introductionManager = EEUISCIFormManager::FUN_005d6904();
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)scenarios->GetControl(kScenarioList);

    list->GetCurrentSelection(index);
    if (list->GetLineCount() > 0) {
        FUN_005c1a28(suffix);
        name = list->GetData(index);
        name = name.GetIndexedSubstring(0, name.Find(suffix) - 1);

        S32 result;

        {
            UWideString directory("Scenarios\\");

            result = DAT_0091978c->FindFile(UString(directory + DAT_00913ab8 + name + DAT_00919718), file);
        }
        if (result == keseOK) {
            if (header.FUN_0053f60a(file) == keseOK) {
                media = header.mMedia;
                media.mUnknown50 = DAT_00913ab8 + media.mUnknown50;
                media.mPicture = DAT_00913ab8 + media.mPicture;
                manager->FUN_00675ca2();
                introductionManager->mMedia = media;
                introductionManager->FUN_005c22a0(file);
                introductionManager->mIsCampaign = true;
                gUserInterfaceThread->FUN_00661e5d(introduction);
            } else {
                gResource->GetString(kStringNoScenario, error);
                error = error + "\n\"" + name + "\"";
                gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cb7f7, true);
            }
        } else {
            gResource->GetString(kStringNoScenario, error);
            error = error + "\n\"" + name + "\"";
            gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cb7f7, true);
        }
    }
    return 0;
}

S32 EEUIECSSEBack::ProcessEvent(UIForm *, UIEntity *)
{
    gUserInterfaceThread->FUN_00661db4(NULL);
    return 0;
}
