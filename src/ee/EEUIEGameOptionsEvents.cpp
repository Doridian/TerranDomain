// The events of the form with the options in a game (EEUIEMGOE*). The original has them in "UI Events\", but the file's
// name isn't known.
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/GEText.h"
#include "../lle/NEMessages.h"
#include "../lle/UIBlinkingButton.h"
#include "../lle/UIBackground.h"
#include "../lle/UIForm.h"
#include "../lle/UIStatusBar.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "EEAUserPauseGame.h"
#include "EEClient.h"
#include "EEColorTable.h"
#include "EEMessages.h"
#include "EEPhysics.h"
#include "EEServer.h"
#include "EEUIESLLoadScreen.h"
#include "EEUIESLSaveScreen.h"
#include "EEUIEvents.h"
#include "EEUIFMainGame.h"
#include "EEUIManager.h"
#include "EEUISCIFormManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"

// The forms, their controls, and the texts (our names)
const U32 kFormValues = 5;
const U32 kFormScenarioIntro = 19;
const U32 kFormLoadScenario = 20;
const U32 kFormMessages = 29;
const U32 kReturnButton = 0;
const U32 kResignButton = 1;
const U32 kPauseButton = 2;
const U32 kRestartButton = 3;
const U32 kMessagesButton = 4;
const U32 kLoadGameButton = 5;
const U32 kLoadScenarioButton = 6;
const U32 kSaveButton = 7;
const U32 kBriefingButton = 8;
const U32 kSettingsButton = 9;
const U32 kExitButton = 10;
const U32 kMenuButton = 3;                      // of the main game's form
const S32 kStringExitTip = 0x2165;
const S32 kStringExit = 0x273b;
const S32 kStringResign = 0x273c;
const S32 kStringRestart = 0x273d;
const S32 kStringReturnToEditor = 0x273e;
const S32 kStringResume = 0x77ca;
const S32 kStringEditor = 0x7a19;
const S32 kStringLoading = 0x8027;

S32 EEUIEMGOEReturnToGame::ProcessEvent(UIForm *, UIEntity *)
{
    return gUserInterfaceThread->FUN_00661db4(NULL);
}

static void FUN_005d05cc(UPTR)
{
    DAT_0091984c->ProcessLocalUserInput(new EEMResign, kNESlotAll);
    gUserInterfaceThread->FUN_00661db4(NULL);
}

S32 EEUIEMGOEResign::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    EEUIManager *manager = (EEUIManager *)form->GetManager();

    gResource->GetString(kStringResign, text);
    manager->FUN_0065c6e5(text, 1, 0, FUN_005d05cc, NULL);
    return 0;
}

static void FUN_005d0656(UPTR)
{
    gUserInterfaceThread->FUN_00661e1e();
}

S32 EEUIEMGOERestartGame::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    EEUIManager *manager = (EEUIManager *)form->GetManager();

    gResource->GetString(kStringRestart, text);
    manager->FUN_0065c6e5(text, 1, 0, FUN_005d0656, NULL);
    return 0;
}

static void FUN_005d06b5(UPTR)
{
    if (DAT_0091984c->IsServer() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0
        && !DAT_0091984c->GetIsMultiplayerSession()) {
        gPhysicsThread->mThread->Post(kPhysicsStop, NULL, NULL, true);
        gUserInterfaceThread->FUN_00661c2e(gUIManager->mUnknown13c);
        gUserInterfaceThread->FUN_00661c5e(true);
    }
}

S32 EEUIEMGOEReturnToEditor::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    EEUIManager *manager = (EEUIManager *)form->GetManager();

    gResource->GetString(kStringReturnToEditor, text);
    manager->FUN_0065c6e5(text, 1, 0, FUN_005d06b5, NULL);
    return 0;
}

S32 EEUIEMGOELoadSavedGame::ProcessEvent(UIForm *, UIEntity *)
{
    UString directory;

    directory = UString("data\\") + UString("Saved Games\\");

    UIEvent *event = new EEUIESLLoadScreen(DAT_00919728, directory);

    gUserInterfaceThread->FUN_00661cf8(event, NULL);
    event->Dereference();
    return 0;
}

S32 EEUIEMGOESaveGame::ProcessEvent(UIForm *, UIEntity *)
{
    UString extension;
    UString directory;

    extension = gUIManager->mUnknown13c == true ? DAT_00919718 : DAT_00919728;
    directory = UString("data\\") + UString(gUIManager->mUnknown13c == true ? "Scenarios\\" : "Saved Games\\");

    UIEvent *event = new EEUIESLSaveScreen(extension, directory);

    gUserInterfaceThread->FUN_00661cf8(event, NULL);
    event->Dereference();
    return 0;
}

S32 EEUIEMGOEPauseGame::ProcessEvent(UIForm *, UIEntity *)
{
    if (DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0) {
        if (DAT_0091984c->IsServer())
            gUserInterfaceThread->FUN_0066192f(new EEAUserPauseGame);
        else
            DAT_0091984c->ProcessLocalUserInput(new NEMClientRequestPause, kNESlotAll);
    }
    return gUserInterfaceThread->FUN_00661db4(NULL);
}

S32 EEUIEMGOEPreviousMessages::ProcessEvent(UIForm *, UIEntity *)
{
    gUserInterfaceThread->FUN_00661e5d(gUIManager->GetFormByID(kFormMessages));
    return 0;
}

// Another turn of the loop closes this form and opens the scenarios' list, without what it does when it's opened
S32 EEUIEMGOELoadScenario::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString name;
    UIForm *introduction = gUIManager->GetFormByID(kFormScenarioIntro);

    if (!mIsAgain) {
        mIsAgain = true;
        gUserInterfaceThread->FUN_00661cf8(this, NULL);
    } else if (DAT_0091984c->IsServer() && DAT_0091984c->GetNumberOfCTsProcessedInPhysics() > 0
               && !DAT_0091984c->GetIsMultiplayerSession() && introduction != NULL) {
        EEUISCIFormManager *manager = EEUISCIFormManager::FUN_005d6904();

        name = gUIManager->GetFormByID(kFormLoadScenario)->GetMusicFileName();
        gUIManager->GetFormByID(kFormLoadScenario)->SetMusicFileName("");
        gUIManager->Pop();
        gUIManager->SwapForm(gUIManager->GetFormByID(kFormLoadScenario));
        gUIManager->GetFormByID(kFormLoadScenario)->SetMusicFileName(name);
        dynamic_cast<EEServer *>(DAT_0091984c)->PauseGame();
        gUserInterfaceThread->FUN_00661c5e(true);
        manager->mIsInGame = false;
        manager->mIsLoadedDirectly = true;
        DAT_00941394 = (UIForm *)gUIManager->mUnknown12c;
    }
    return 0;
}

S32 EEUIEMGOEGameSettings::ProcessEvent(UIForm *form, UIEntity *)
{
    UIEvent *event = new EEUIEGSEInGameOpen;

    form->GetManager()->GetFormByID(kFormValues)->SetFormOpenEvent(event);
    event->Dereference();
    return gUserInterfaceThread->FUN_00661e5d(form->GetManager()->GetFormByID(kFormValues));
}

static void FUN_005d0b4f(UPTR)
{
    UWideString text;

    if (!(DAT_0091984c->IsServer() ? ((NESynchronousServer *)DAT_0091984c)->IsLoading()
                                   : ((NESynchronousClient *)DAT_0091984c)->IsMigrating()))
        FUN_00663432();
    else {
        gResource->GetString(kStringLoading, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
}

S32 EEUIEMGOEExitGame::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    EEUIManager *manager = (EEUIManager *)form->GetManager();

    gResource->GetString(kStringExit, text);
    manager->FUN_0065c6e5(text, 1, 0, FUN_005d0b4f, NULL);
    return 0;
}

S32 EEUIEMGOEOpenOptionsScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    EEWorld::DAT_00918300.FUN_0052f7f6();
    ((UIBlinkingButton *)gUIManager->mUnknown12c->GetControl(kMenuButton))->SetIsBlinking(false);
    if (EEWorld::DAT_00918300.mUnknownba2 == true) {
        gResource->GetString(kStringResume, text);

        UIButton *button = (UIButton *)form->GetControl(kPauseButton);

        button->SetText(text, button->GetGEText()->GetFont());
    }

    UIEvent *closeEvent = new EEUIEMGOECloseOptions;
    form->SetFormCloseEvent(closeEvent);
    closeEvent->Dereference();

    UIEvent *event = new EEUIEMGOEReturnToGame;
    form->GetControl(kReturnButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    event = new EEUIEMGOEResign;
    form->GetControl(kResignButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    event = new EEUIEMGOEPauseGame;
    form->GetControl(kPauseButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    event = new EEUIEMGOEPreviousMessages;
    form->GetControl(kMessagesButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    event = new EEUIEMGOEGameBriefing;
    form->GetControl(kBriefingButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    event = new EEUIEMGOEGameSettings;
    form->GetControl(kSettingsButton)->SetTriggerEvent(kTriggerButtonUp, event);
    event->Dereference();
    if (DAT_0091984c->IsServer() == true) {
        event = new EEUIEMGOESaveGame;
        form->GetControl(kSaveButton)->SetTriggerEvent(kTriggerButtonUp, event);
        event->Dereference();
        form->GetControl(kSaveButton)->SetDisplayMode(kDisplayShown);
    } else
        form->GetControl(kSaveButton)->SetDisplayMode(kDisplayHidden);
    if (DAT_0091984c->GetIsMultiplayerSession()) {
        form->GetControl(kRestartButton)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kLoadGameButton)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kLoadScenarioButton)->SetDisplayMode(kDisplayHidden);
    } else {
        form->GetControl(kRestartButton)->SetDisplayMode(kDisplayShown);
        form->GetControl(kLoadGameButton)->SetDisplayMode(kDisplayShown);
        form->GetControl(kLoadScenarioButton)->SetDisplayMode(kDisplayShown);
        event = new EEUIEMGOELoadSavedGame;
        form->GetControl(kLoadGameButton)->SetTriggerEvent(kTriggerButtonUp, event);
        event->Dereference();
        event = new EEUIEMGOELoadScenario;
        form->GetControl(kLoadScenarioButton)->SetTriggerEvent(kTriggerButtonUp, event);
        event->Dereference();
        event = new EEUIEMGOERestartGame;
        form->GetControl(kRestartButton)->SetTriggerEvent(kTriggerButtonUp, event);
        event->Dereference();
    }
    SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
    if (gUIManager->mUnknown13c == true) {
        event = new EEUIEMGOEReturnToEditor;
        form->GetControl(kExitButton)->SetTriggerEvent(kTriggerButtonUp, event);
        event->Dereference();
        gResource->GetString(kStringEditor, text);

        UIButton *button = (UIButton *)form->GetControl(kExitButton);

        button->SetText(text, button->GetGEText()->GetFont());
        button->SetStringTableID(kStringReturnToEditor);
    } else {
        event = new EEUIEMGOEExitGame;
        form->GetControl(kExitButton)->SetTriggerEvent(kTriggerButtonUp, event);
        event->Dereference();
        form->GetControl(kExitButton)->SetStringTableID(kStringExitTip);
    }
    if (EEWorld::DAT_00918300.GetOwnPlayer()->mUnknown467 == true || EEWorld::DAT_00918300.mOptions.mField_409 == true)
        form->GetControl(kResignButton)->SetDisplayMode(kDisplayHidden);
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

#ifdef PORT
// What the loading form shows: who plays, with a bar each for how far he is. The original's (005d12ac) isn't in our
// sources, as it has two texts of the game in it, encrypted, for the first two controls: here they stay out

enum {
    kLoadingLine = 0,                   // controls
    kLoadingLine2 = 1,
    kLoadingNames = 4,
    kLoadingBars = 20,
    kLoadingBackground = 0x84
};

S32 EEUIESSEOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    EEPlayerOptions player;
    U32 count = 0;

    EEWorld::DAT_00918300.mUnknown51c.mLock->ReadLock();
    ((UITextLabel *)form->GetControl(kLoadingLine))->SetText(DAT_00919748);
    ((UITextLabel *)form->GetControl(kLoadingLine2))->SetText(UWideString(""));
    if (DAT_0091984c->GetNumHumanPlayers() > 1) {
        for (U32 i = 0; i < kNumPlayerOptions; i++) {
            player = EEWorld::DAT_00918300.mUnknown51c.mPlayers[i];
            if (player.mField_34 == true)
                gUserInterfaceThread->mPlayer = count;
            if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver) {
                // the bars are by the place among those shown, as the names are
                UITextLabel *name = (UITextLabel *)form->GetControl(kLoadingNames + count);
                UIStatusBar *bar = (UIStatusBar *)form->GetControl(kLoadingBars + count);

                name->SetDisplayMode(kDisplayShown);
                name->SetText(player.mName);
                bar->SetDisplayMode(kDisplayShown);
                bar->SetStatusBarOpacity(1.0f);
                if (player.mType == kPlayerTypeObserver)
                    bar->SetStatusBarColor(GEColor(1.0f, 1.0f, 1.0f));
                else
                    bar->SetStatusBarColor(EEColorTable::FUN_00526b85(player.mColor));
                bar->SetCurrentRangeValue(0);
                count++;
            }
        }

        // it ends below the last name
        UIBackground *background = form->GetBackgroundByID(kLoadingBackground);
        GERectangle rectangle = background->GetRectangle();

        rectangle.SetBottom(form->GetControl(kLoadingNames + count - 1)->GetRectangle().GetBottom() + 3.0f);
        background->SetRectangle(rectangle);
        background->SetVisibility(true);
    } else
        form->GetBackgroundByID(kLoadingBackground)->SetVisibility(false);
    EEWorld::DAT_00918300.mUnknown51c.mLock->ReadUnlock();
    return 0;
}
#endif
