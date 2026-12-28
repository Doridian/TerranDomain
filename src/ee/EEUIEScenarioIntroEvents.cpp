// The events of the form that introduces a scenario (EEUIESIE*). The original has them in "UI Events\", but the file's
// name isn't known.
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/NESynchronousServer.h"
#include "../lle/SESoundManager.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EECampaignFormManager.h"
#include "EEGameOptions.h"
#include "EEMessages.h"
#include "EEServer.h"
#include "EESoundObject.h"
#include "EEUIBMapBackground.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUISCIFormManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The forms, the introduction's controls and backgrounds, and the texts (our names)
const U32 kFormScenarioIntro = 19;
const U32 kFormLoadScenario = 20;
const U32 kMapButton = 0;
const U32 kMovieButton = 4;
const U32 kStartButton = 5;
const U32 kTextLabel = 7;
const U32 kTitleLabel = 8;
const U32 kPictureBackground = (U32)-2;
const U32 kTextBackground = 0x49;
const U32 kUnknownBackground = 0x81;
const S32 kStringBriefing = 0x1ba3;
const S32 kStringHistory = 0x1ba4;
const S32 kStringHints = 0x1ba5;
const U32 kSoundFlags = 0x31;

static U32 DAT_00941390 = (U32)-1;              // the instance of the scenario's sound

S32 EEUIESIEBack::ProcessEvent(UIForm *, UIEntity *)
{
    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

    gUIManager->GetFormByID(kFormScenarioIntro)->GetControl(kTitleLabel)->SetDisplayMode(kDisplayHidden);
    if (manager != NULL) {
        if (manager->mIsInGame)
            gUserInterfaceThread->FUN_00661db4(NULL);
        else if (manager->mIsLoadedDirectly)
            gUserInterfaceThread->FUN_00661e5d(gUIManager->mUnknown12c);
        else if (manager->mIsCampaign)
            gUserInterfaceThread->FUN_00661db4(NULL);
        else
            gUserInterfaceThread->FUN_00661e5d(gUIManager->GetFormByID(kFormLoadScenario));
    }
    return 0;
}

S32 EEUIESIEBriefing::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString text;
    UWideString title;
    UIForm *form = gUIManager->GetFormByID(kFormScenarioIntro);
    UIBackground *background = form->GetBackgroundByID(kTextBackground);
    UITextLabel *label = (UITextLabel *)form->GetControl(kTextLabel);
    UITextLabel *titleLabel = (UITextLabel *)gUIManager->GetFormByID(kFormScenarioIntro)->GetControl(kTitleLabel);

    gResource->GetString(kStringBriefing, title);
    titleLabel->SetText(title);
    titleLabel->SetDisplayMode(kDisplayShown);
    background->SetVisibility(true);

    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

    if (manager != NULL) {
        form->SetTabStop(1);
        text = manager->FUN_005d6963();
        label->DeleteArray();
        label->AppendText(text);
    }
    if (manager->mUnknowna4) {
        if (label->GetLineCount() > 0)
            label->SetStartingDisplayLine(label->GetLineCount() - 1);
        manager->mUnknowna4 = false;
    }
    return 0;
}

S32 EEUIESIEClose::ProcessEvent(UIForm *form, UIEntity *)
{
    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();
    UIBackground *picture = form->GetBackgroundByID(kPictureBackground);

    if (manager != NULL) {
        manager->FUN_005d6cfe(false);
        manager->mIsInGame = false;
        manager->mIsLoadedDirectly = false;
    }
    if (DAT_00941390 != (U32)-1) {
        gSoundManager->Stop(DAT_00941390, false);
        gSoundManager->SetLatency(200);
    }
    if (picture != NULL)
        form->RemoveBackground(picture);
    Sleep(500);
    return 0;
}

S32 EEUIESIEHints::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    UWideString title;
    UIBackground *background = form->GetBackgroundByID(kTextBackground);
    UITextLabel *label = (UITextLabel *)form->GetControl(kTextLabel);
    UITextLabel *titleLabel = (UITextLabel *)gUIManager->GetFormByID(kFormScenarioIntro)->GetControl(kTitleLabel);

    gResource->GetString(kStringHints, title);
    titleLabel->SetText(title);
    titleLabel->SetDisplayMode(kDisplayShown);
    background->SetVisibility(true);

    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

    if (manager != NULL) {
        text = manager->FUN_005d6c0c();
        label->DeleteArray();
        label->AppendText(text);
    }
    return 0;
}

S32 EEUIESIEHistory::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString text;
    UWideString title;
    UIForm *form = gUIManager->GetFormByID(kFormScenarioIntro);
    UIBackground *background = form->GetBackgroundByID(kTextBackground);
    UITextLabel *label = (UITextLabel *)form->GetControl(kTextLabel);
    UITextLabel *titleLabel = (UITextLabel *)gUIManager->GetFormByID(kFormScenarioIntro)->GetControl(kTitleLabel);

    gResource->GetString(kStringHistory, title);
    titleLabel->SetText(title);
    titleLabel->SetDisplayMode(kDisplayShown);
    background->SetVisibility(true);

    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

    if (manager != NULL) {
        text = manager->FUN_005d6bf7();
        label->DeleteArray();
        label->AppendText(text);
    }
    return 0;
}

S32 EEUIESIEMap::ProcessEvent(UIForm *form, UIEntity *)
{
    UIBackground *background = form->GetBackgroundByID(kTextBackground);
    UITextLabel *label = (UITextLabel *)form->GetControl(kTextLabel);

    gUIManager->GetFormByID(kFormScenarioIntro)->GetControl(kTitleLabel)->SetDisplayMode(kDisplayHidden);
    label->DeleteArray();
    background->SetVisibility(false);
    return 0;
}

// The film, and then the sound; without one the sound at once
S32 EEUIESIEMovie::ProcessEvent(UIForm *, UIEntity *)
{
    FSFileSpec movie;
    UIForm *form = gUIManager->GetFormByID(kFormScenarioIntro);
    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

    if (manager != NULL) {
        UIEvent *event = new EEUIESIESoundOver;

        if (manager->FUN_005d6a51()) {
            form->GetEntityGroup(0)->Disable();
            manager->FUN_005d6c49(movie);
            gUserInterfaceThread->FUN_00661d17(movie, event);
        } else
            gUserInterfaceThread->FUN_00661cf8(event, NULL);
        event->Dereference();
    }
    return 0;
}

// The film is over: the sound starts, and the instructions are shown
S32 EEUIESIESoundOver::ProcessEvent(UIForm *, UIEntity *)
{
    UString name;
    UString lowerName;
    UString directory;
    FSFileSpec file;
    UIForm *form = gUIManager->GetFormByID(kFormScenarioIntro);

    if (DAT_00941390 != (U32)-1)
        gSoundManager->Stop(DAT_00941390, false);

    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

    if (manager != NULL) {
        form->GetEntityGroup(0)->Enable();
        if (manager->FUN_005d6b70()) {
            U32 sample;

            manager->FUN_005d6c99(file);
            name = file.GetFile();
            lowerName = name;
            lowerName.ToLower();
            directory = UWideString("Sounds\\");
            directory.ToLower();
            if (lowerName.Find(directory) == lowerName.GetLength())
                name = UString("Sounds\\") + name;
            gSoundManager->SetLatency(500);
            FUN_00534d85(name, kSoundFlags, &sample, &DAT_00941390, false);
            gSoundManager->RegisterOneShotSound(sample, DAT_00941390);
        }

        UIEvent *event = new EEUIESIEBriefing;

        gUserInterfaceThread->FUN_00661cf8(event, NULL);
        event->Dereference();
    }
    return 0;
}

S32 EEUIESIEOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    FSFileSpec file;
    UString name;
    UString lowerName;
    UString directory;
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

    DAT_00941390 = (U32)-1;

    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

    if (manager != NULL) {
        UITextureBackground *picture = (UITextureBackground *)form->GetBackgroundByID(kPictureBackground);

        manager->FUN_005d6c21(file);
        name = file.GetFile();
        lowerName = name;
        lowerName.ToLower();
        directory = UWideString("Scenarios\\");
        directory.ToLower();
        if (lowerName.Find(directory) == lowerName.GetLength())
            name = UString("Scenarios\\") + name;
        if (picture == NULL || strcmp(picture->GetTextureFileName(), name) != 0) {
            if (picture != NULL)
                form->RemoveBackground(picture);
            if (manager->FUN_005d6978()) {
                form->LockDrawBackground();

                UIBackground *background = new EEUIBMapBackground(kPictureBackground, name, description,
                                                                  textureRectangle, layout, form, 2, 0, 0, true);

                background->Open();
                form->UnlockDrawBackground();
            }
        }
    }
    form->GetBackgroundByID(kUnknownBackground)->SetVisibility(false);

    UIControl *mapButton = form->GetControl(kMapButton);

    if (!manager->FUN_005d6978())
        mapButton->SetDisplayMode(kDisplayHidden);
    else
        mapButton->SetDisplayMode(kDisplayShown);

    UIControl *movieButton = form->GetControl(kMovieButton);

    if (!manager->FUN_005d6a51() && !manager->FUN_005d6b70())
        movieButton->SetDisplayMode(kDisplayHidden);
    else
        movieButton->SetDisplayMode(kDisplayShown);

    UIControl *startButton = form->GetControl(kStartButton);

    if (manager->mIsInGame)
        startButton->SetDisplayMode(kDisplayHidden);
    else
        startButton->SetDisplayMode(kDisplayShown);

    UIEvent *event;

    if (!manager->mIsInGame && !manager->mIsLoadedDirectly)
        event = new EEUIESIEMovie;
    else {
        event = new EEUIESIEBriefing;
        if (manager->mIsInGame)
            manager->mUnknowna4 = true;
    }
    if (manager->FUN_005d6963().GetLength() == 0 && manager->FUN_005d6c0c().GetLength() == 0
        && manager->FUN_005d6bf7().GetLength() == 0 && !manager->FUN_005d6978() && !manager->FUN_005d6a51()
        && !manager->FUN_005d6b70())
        form->GetManager()->AddEventToTrigger(new EEUIESIEStart, form, NULL);
    else {
        gUserInterfaceThread->FUN_00661cf8(event, NULL);
        event->Dereference();
    }
    return 0;
}

S32 EEUIESIEStart::ProcessEvent(UIForm *, UIEntity *)
{
    FSFileSpec file;
    std::vector<EEServer *> unused;

    gUIManager->GetFormByID(kFormScenarioIntro)->GetControl(kTitleLabel)->SetDisplayMode(kDisplayHidden);

    EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

    if (manager != NULL && manager->FUN_005d6c71(file)) {
        gSoundManager->SetMasterVolume(0.0f);
        if (manager->mIsLoadedDirectly) {
            gUserInterfaceThread->FUN_00661cb8(file);
            manager->mIsLoadedDirectly = false;
        } else if (!manager->mIsInGame) {
            EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
            EEWorld::DAT_00918300.mUnknown51c.FUN_00524ed6();
            if (manager->mIsCampaign) {
                EECampaignFormManager *campaign = EECampaignFormManager::FUN_00675bb3();

                EEWorld::DAT_00918300.mUnknown51c.mGameType = 4;
                EEWorld::DAT_00918300.mUnknown51c.mDifficultyLevel = campaign->mDifficultyLevel;
                EEWorld::DAT_00918300.mUnknown51c.mField_380 = campaign->mCampaignName;
                EEWorld::DAT_00918300.mUnknown51c.mField_3fc = campaign->mChecksum;
                EEWorld::DAT_00918300.mUnknown51c.mField_394 = campaign->mScenarioName;
                EEWorld::DAT_00918300.mUnknown51c.mField_3bc = campaign->mRequiredCivilization;
            } else {
                EEWorld::DAT_00918300.mUnknown51c.mGameType = 1;
                DAT_00918ea8.mValues.mLastScenarioFile = file.GetFile().GetIndexedSubstring(0, file.GetFile().GetLength() - 5);
            }
            EEWorld::DAT_00918300.mUnknown51c.SetMapType(file.GetFile());
            EEWorld::DAT_00918300.mUnknown51c.mField_408 = false;
            EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
            delete DAT_0091984c;
            DAT_0091984c = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
            ((EEServer *)DAT_0091984c)->StartThreads();
            ((EEServer *)DAT_0091984c)->mNumStartLoadingResponses = 0;
            ((EEServer *)DAT_0091984c)->StopPing();
            ((EEServer *)DAT_0091984c)->mLoadingState = 1;
            EEMessage *message = new EEMStartLoading(1, TMGetTime());
            EEMessage::DAT_008cfa04 = false;
            DAT_0091984c->ProcessLocalUserInput(message, kNESlotAll);
        }
    }
    return 0;
}
