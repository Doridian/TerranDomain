// The events of the form that a campaign's scenario is chosen in (EEUIECSSE*). The original has them in "UI Events\", but
// the file's name isn't known.
#define FSARCHIVE_FINDFILE_IMPORTED
#include "../lle/ErrorSystem.h"
#include "../lle/FileSystem.h"
#include "../lle/FSArchive.h"
#include "../lle/FSPath.h"
#include "../lle/TSLocks.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"

#include <algorithm>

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

// The forms, the controls and the picture behind them, and the texts (our names)
const U32 kFormScenarioIntro = 19;
const U32 kFormCampaignScenarios = 33;
const U32 kScenarioList = 2;
const U32 kDescriptionLabel = 4;
const U32 kDifficultyLabel = 5;
const U32 kDifficultyBox = 6;
const U32 kStartButton = 7;
const U32 kBackButton = 8;
const U32 kCampaignList = 9;                        // nothing fills it
const U32 kProgressLabel = 10;
const U32 kPictureBackground = (U32)-2;
const S32 kStringNoDescription = 0x1bd4;
const S32 kStringNoOpen = 0x1bf0;
const S32 kStringEasy = 0x763d;
const S32 kStringMedium = 0x7628;
const S32 kStringHard = 0x763e;
const S32 kStringProgress = 0x7c3d;
const S32 kStringAllCompleted = 0x7c3e;
const S32 kStringCompleted = 0x7c3f;

const U32 kAnyChecksum = 1;                         // FUN_00675bfd: not a campaign of the game's

static const S32 DAT_008308a0[] = {kStringEasy, kStringMedium, kStringHard};

static UString DAT_00941118("default");              // the player whose completed scenarios are read

static void FUN_005c11b7(U32 checksum, bool isFirst);
static void FUN_005c1a28(UWideString &suffix);
static void FUN_005c1a82(std::vector<UWideString> &completed);
static void FUN_005c1bcd();

static void FUN_004cb7f7(UPTR)
{
    gUserInterfaceThread->FUN_00661db4(NULL);
}

S32 EEUIECSSEFormOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    UIForm *scenarios = form->GetManager()->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    U32 checksum = EECampaignFormManager::FUN_00675bfd(manager->mCampaignName);
    UIEvent *event;

    scenarios->GetControl(kDifficultyBox)->SetDisplayMode(kDisplayShown);
    scenarios->GetControl(kDifficultyLabel)->SetDisplayMode(kDisplayShown);
    event = new EEUIECSSESelectCampaign;
    scenarios->GetControl(kCampaignList)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIECSSESelectScenario;
    scenarios->GetControl(kScenarioList)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIECSSESelectDifficultyLevel;
    scenarios->GetControl(kDifficultyBox)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIECSSEStartScenario;
    scenarios->GetControl(kStartButton)->SetTriggerEvent(kTriggerLineUp, event);
    event->Dereference();
    event = new EEUIECSSEBack;
    scenarios->GetControl(kBackButton)->SetTriggerEvent(kTriggerLineUp, event);
    event->Dereference();
    FUN_005c11b7(checksum, true);
    return 0;
}

// Reads the campaign and shows its scenarios: of a campaign that isn't the learning one those that are completed, and the
// next. checksum: what the archive's has to be, kAnyChecksum, or 0 to leave out the check.
static void FUN_005c11b7(U32 checksum, bool isFirst)
{
    Class_00675e7f progress;
    std::vector<UWideString> completed;
    std::vector<UWideString> scenarios;
    FSArchive archive;
    UWideString suffix;
    UWideString path;
    UWideString picture;
    UWideString progressText;
    UWideString text;
    UWideString error;
    UString pictureName;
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
    FSFileSpec *file = NULL;
    FSFileSpec *pictureFile = NULL;
    bool isRight = true;
    UIForm *form = gUIManager->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    Class_00672a14 *campaign = &manager->mCampaign;
    UITextLabel *progressLabel = (UITextLabel *)form->GetControl(kProgressLabel);
    U32 i;

    FUN_00534f42();

    UIListBox<UWideString> *list = (UIListBox<UWideString> *)form->GetControl(kScenarioList);
    list->DeleteAllEntries();

    UIComboBox *difficulty = (UIComboBox *)form->GetControl(kDifficultyBox);
    difficulty->DeleteAllEntries();
    for (i = 0; i < sizeof(DAT_008308a0) / sizeof(DAT_008308a0[0]); i++) {
        gResource->GetString(DAT_008308a0[i], text);
        difficulty->AppendLine(text);
    }

    UIBackground *background = form->GetBackgroundByID(kPictureBackground);
    if (background != NULL)
        form->RemoveBackground(background);
    path = "Campaigns\\" + manager->mCampaignName + (const char *)DAT_009196f8;
    if (campaign->FUN_00672f9f(path, error, false)) {
        if (checksum != 0) {
            manager->FUN_00675ca2();
            if (checksum != kAnyChecksum && checksum != manager->mChecksum)
                isRight = false;
        }

        S32 status = DAT_0091978c->FindFile(UString(path), file);

        if (status == keseOK && isRight) {
            archive.SetArchive(*file);
            DAT_0091978c->AddArchive(archive, true);
            FUN_00535c70();
            if (isFirst) {
                picture = campaign->FUN_00672f82();
                pictureName = UString("Scenarios\\" + DAT_00913ab8 + picture);
                if (DAT_0091978c->FindFile(pictureName, pictureFile) == keseOK) {
                    form->LockDrawBackground();
                    background = new EEUIBMapBackground(kPictureBackground, pictureName, description, textureRectangle,
                                                        layout, form, 2, 0, 0, true);
                    background->Open();
                    form->UnlockDrawBackground();
                    delete pictureFile;
                }
            }
            scenarios = campaign->FUN_00672f8e();
            completed.clear();
            manager->FUN_00675ca2();
            status = progress.FUN_0067650f(UWideString(DAT_00941118), manager->mCampaignName, manager->GetChecksum(), false);
            if (status == keseOK)
                progress.FUN_00675f19(completed);
            FUN_005c1a28(suffix);
            if (!manager->mIsLearning) {
                for (i = 0; i <= completed.size(); i++) {
                    if (i < scenarios.size()) {
                        if (i < completed.size()) {
                            std::vector<UWideString>::iterator known;

                            known = std::find(scenarios.begin(), scenarios.end(), completed[i]);
                            if (known != scenarios.end())
                                list->AppendLine(scenarios[i] + suffix);
                        } else {
                            list->AppendLine(scenarios[i]);
                            break;
                        }
                    }
                }
                if (completed.size() != 0) {
                    if (completed.size() == scenarios.size())
                        gResource->GetString(kStringAllCompleted, progressText);
                    else {
                        gResource->GetString(kStringProgress, text);
                        sprintf(progressText, text, completed.size(), scenarios.size());
                    }
                    progressLabel->SetDisplayMode(kDisplayShown);
                    progressLabel->DeleteArray();
                    progressLabel->AppendText(progressText);
                } else
                    progressLabel->SetDisplayMode(kDisplayHidden);
            } else {
                for (i = 0; i < scenarios.size(); i++) {
                    std::vector<UWideString>::iterator known = std::find(completed.begin(), completed.end(), scenarios[i]);
                    if (known == completed.end())
                        list->AppendLine(scenarios[i]);
                    else
                        list->AppendLine(scenarios[i] + suffix);
                }
                progressLabel->SetDisplayMode(kDisplayHidden);
            }
            FUN_005c1a82(completed);
            FUN_005c1bcd();
        } else {
            gResource->GetString(kStringNoOpen, error);
            error = error + "\n\"" + path + "\"";
            gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cb7f7, true);
        }
        delete file;
    } else {
        error = error + "\n\"" + path + "\"";
        gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cb7f7, true);
    }
}

// what stands behind the name of a scenario that is completed
static void FUN_005c1a28(UWideString &suffix)
{
    gResource->GetString(kStringCompleted, suffix);
    suffix = " " + suffix;
}

// selects the last scenario, or the learning campaign's first that isn't completed
static void FUN_005c1a82(std::vector<UWideString> &completed)
{
    UWideString name;
    UWideString suffix;
    UIForm *form = gUIManager->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)form->GetControl(kScenarioList);
    U32 count = list->GetLineCount();

    if (manager->mIsLearning) {
        FUN_005c1a28(suffix);
        for (U32 i = 0; i < list->GetLineCount(); i++) {
            count = i + 1;
            name = *(list->GetDataArray().begin() + i);
            name = name.GetIndexedSubstring(0, name.Find(suffix) - 1);

            std::vector<UWideString>::iterator known = std::find(completed.begin(), completed.end(), name);
            if (known == completed.end())
                break;
        }
    }
    list->ChangeSelectionIndex(count != 0 ? count - 1 : 0, true, false);
}

static void FUN_005c1bcd()
{
    ((UIComboBox *)gUIManager->GetFormByID(kFormCampaignScenarios)->GetControl(kDifficultyBox))
        ->SetCurrentSelection(DAT_00918ea8.mValues.mComputerPlayerDifficultyLevel);
}

S32 EEUIECSSESelectCampaign::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString name;
    U32 index = 0;
    UIForm *scenarios = form->GetManager()->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    UIListBox<UWideString> *campaigns = (UIListBox<UWideString> *)scenarios->GetControl(kCampaignList);

    campaigns->GetCurrentSelection(index);
    name = campaigns->GetData(index);
    manager->mCampaignName = name;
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

        S32 status = DAT_0091978c->FindFile(
            UString("Scenarios\\" + DAT_00913ab8 + name + (const char *)DAT_00919718), file);

        if (status == keseOK && header.FUN_0053f60a(file) == keseOK) {
            media = header.mMedia;
            description = manager->mDescription;
            if (description.GetLength() == 0)
                gResource->GetString(kStringNoDescription, description);

            UITextLabel *label = (UITextLabel *)scenarios->GetControl(kDescriptionLabel);

            label->DeleteArray();
            label->AppendText(description);
            manager->mScenarioName = name;
        }
    }
    delete file;
    return 0;
}

S32 EEUIECSSESelectDifficultyLevel::ProcessEvent(UIForm *, UIEntity *)
{
    UIForm *form = gUIManager->GetFormByID(kFormCampaignScenarios);
    EECampaignFormManager *manager = EECampaignFormManager::FUN_00675bb3();
    U32 level = ((UIComboBox *)form->GetControl(kDifficultyBox))->GetSelection();

    manager->mDifficultyLevel = level;
    DAT_00918ea8.mValues.mComputerPlayerDifficultyLevel = level;
#ifdef PORT                                     // a campaign's computer players are the original's, a random map's stay what they were
    DAT_00918ea8.mValues.mDifficultyLevel = level | (DAT_00918ea8.mValues.mDifficultyLevel & (kComputersPlayFair | kRules));
#else
    DAT_00918ea8.mValues.mDifficultyLevel = level;
#endif
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
    EEWorld::DAT_00918300.mUnknown51c.mDifficultyLevel = level;
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
    DAT_00918ea8.FUN_0052bc48(EEWorld::DAT_00918300.mUnknown51c);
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

        S32 status = DAT_0091978c->FindFile(
            UString("Scenarios\\" + DAT_00913ab8 + name + (const char *)DAT_00919718), file);

        if (status == keseOK) {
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
                gResource->GetString(kStringNoOpen, error);
                error = error + "\n\"" + name + "\"";
                gUIManager->FUN_0065c6a9(error, 1, 0, FUN_004cb7f7, true);
            }
        } else {
            gResource->GetString(kStringNoOpen, error);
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

