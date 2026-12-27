// The events of the main menu (EEUIEMSE*), the menu of tools (EEUIEEEE*) and the one for a single player (EEUIESPE*).
// The original has a file for each in "UI Events\\", but not their names.
#include "../lle/NEMessages.h"
#include "../lle/TSLocks.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0052198c.h"
#include "Class_0052aa81.h"
#include "EEAJoinOrHostAGame.h"
#include "EEGameOptions.h"
#include "EEServer.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWonNet.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"

// Less is inline in the original than in ours (docs/GAMECODE.md)
#define LESS_INLINING EEWorld::DAT_00918300.mUnknown9c0.size()
#define LESS_INLINING_4 LESS_INLINING; LESS_INLINING; LESS_INLINING; LESS_INLINING

// The forms and their controls, and the texts (our names)
const U32 kFormGameSettings = 5;
const U32 kFormSinglePlayer = 6;
const U32 kFormPlayCampaign = 8;
const U32 kFormTools = 9;
const U32 kFormLoadGame = 13;
const U32 kFormLoadScenario = 20;
const U32 kFormCampaignEditor = 24;
const U32 kFormGameSetup = 26;
const U32 kFormMultiPlayer = 30;
const U32 kMainVersion = 5;
const U32 kMainCopyright = 8;
const U32 kSinglePlayerName = 8;
const S32 kStringDefaultName = 0x5048;
const S32 kStringComputerName = 0x7621;
const S32 kStringInvalidName = 0x2714;
const U32 kKeyD = 0x20;
const U32 kKeyControl = 0xe0;
const U32 kKeyShift = 0xe1;
const U32 kNoHotKey = 0x7fff;

bool FUN_0067f2a5(bool isStarted);              // whether to play in the lobby; always, when it hasn't started
void FUN_0067dcef();                            // the lobby

static Class_0052198c DAT_00941140;             // the civilization that is made outside a game

// --- the main menu ---------------------------------------------------------------------

S32 EEUIEMSEGameSettings::ProcessEvent(UIForm *form, UIEntity *)
{
    UIEvent *event = new EEUIEGSEOutOfGameOpen;

    form->GetManager()->GetFormByID(kFormGameSettings)->SetFormOpenEvent(event);
    event->Dereference();
    form->GetManager()->Push(form->GetManager()->GetFormByID(kFormGameSettings));
    return 0;
}

S32 EEUIEMSEExitGame::ProcessEvent(UIForm *, UIEntity *)
{
    gUserInterfaceThread->FUN_00661c49();
    return 0;
}

S32 EEUIEMSESinglePlayer::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EEUIManager *)form->GetManager())->mUnknown13c = false;
    DAT_00917998 = false;

    UIEvent *event = new EEUIESPEOpen;

    form->GetManager()->GetFormByID(kFormSinglePlayer)->SetFormOpenEvent(event);
    event->Dereference();
    form->GetManager()->Push(form->GetManager()->GetFormByID(kFormSinglePlayer));
    return 0;
}

S32 EEUIEMSEMultiPlayer::ProcessEvent(UIForm *form, UIEntity *)
{
    EEUIManager *manager = (EEUIManager *)form->GetManager();

    manager->mUnknown13c = false;
    DAT_00917998 = true;
    if (FUN_0067f2a5(false))
        FUN_0067dcef();
    else {
        UIEvent *event = new EEUIEMSOpenMultiplayerScreen;

        manager->GetFormByID(kFormMultiPlayer)->SetFormOpenEvent(event);
        event->Dereference();
        manager->Push(manager->GetFormByID(kFormMultiPlayer));
    }
    return 0;
}

S32 EEUIEMSEOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString version;

    form->GetControl(kMainCopyright)->SetDisplayMode(kDisplayShown);
    sprintf(version, "%s", (const char *)DAT_00913260);
    ((UITextLabel *)form->GetControl(kMainVersion))->SetText(version);
    form->AddHotKey(kKeyD, kKeyControl, kNoHotKey, kNoHotKey, NULL, NULL, new EEUIEMGDumpLoadedMedia(false, true), NULL,
                    0, false);
    form->AddHotKey(kKeyD, kKeyControl, kKeyShift, kNoHotKey, NULL, NULL, new EEUIEMGDumpLoadedMedia(true, true), NULL,
                    0, false);
    ((EEUIManager *)form->GetManager())->FUN_0065c618();
    if (DAT_00919850 != NULL) {
        EEWonNet *lobby = DAT_00919850;

        DAT_00919850 = NULL;
        delete lobby;
    }
    return 0;
}

// --- the menu of tools -----------------------------------------------------------------

S32 EEUIEEEESubMenuOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EEUIManager *)form->GetManager())->mUnknown13c = false;
    DAT_00917998 = false;
    form->GetManager()->Push(form->GetManager()->GetFormByID(kFormTools));
    return 0;
}

S32 EEUIEEEEEditor::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EEUIManager *)form->GetManager())->mUnknown13c = false;
    DAT_00917998 = false;
    form->GetManager()->Push(form->GetManager()->GetFormByID(kFormCampaignEditor));
    return 0;
}

S32 EEUIEEEEScenarioEditor::ProcessEvent(UIForm *form, UIEntity *)
{
    EEUIManager *manager = (EEUIManager *)form->GetManager();

    manager->FUN_0065b9f5();
    manager->FUN_0065c75d();
    return 0;
}

S32 EEUIEEEECivBuilder::ProcessEvent(UIForm *, UIEntity *)
{
    DAT_00941140.mBonuses.clear();
    DAT_00941140.mPoints = DAT_00941140.mAllPoints;
    DAT_00941140.FUN_00521ea7(DAT_00917bb0.GetField_10(kPointsOfNewCivilization));
    gUserInterfaceThread->FUN_00661d97(&DAT_00941140, false);
    return 0;
}

// --- the menu for a single player ------------------------------------------------------

S32 EEUIESPEOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    ((UIEditBox *)form->GetControl(kSinglePlayerName))->SetText(DAT_00918ea8.GetPlayerName());
    return 0;
}

S32 EEUIESPECampaign::ProcessEvent(UIForm *, UIEntity *)
{
    UIForm *campaigns = gUIManager->GetFormByID(kFormPlayCampaign);
    UIEvent *event = new EEUIEPCEFormOpen;

    campaigns->SetFormOpenEvent(event);
    event->Dereference();
    gUserInterfaceThread->FUN_00661dcd(campaigns);
    return 0;
}

S32 EEUIESPECivCampaign::ProcessEvent(UIForm *form, UIEntity *)
{
    DAT_00941394 = NULL;
    gUIManager->Push(form->GetManager()->GetFormByID(kFormLoadScenario));
    return 0;
}

S32 EEUIESPELoadGame::ProcessEvent(UIForm *form, UIEntity *)
{
    gUIManager->Push(form->GetManager()->GetFormByID(kFormLoadGame));
    return 0;
}

// The next game's players are the one here and a computer's; the form lets him change them
S32 EEUIESPERandomMap::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString name;
    EEPlayerOptions computer;
    EEPlayerOptions own;
    EEPlayerOptions nobody;
    UIManager *manager = form->GetManager();

    EEGameOptions::DAT_0091881c.mLock->WriteLock();
    EEGameOptions::DAT_0091881c = DAT_00918ea8.FUN_0049740f();
    name = ((UIEditBox *)form->GetControl(kSinglePlayerName))->GetText(0);
    if (name.GetLength() == 0)
        gResource->GetString(kStringDefaultName, name);
    else
        DAT_00918ea8.SetPlayerName(name);
    if (FUN_004031e8(name)) {
        own.mColor = 0;
        own.mField_34 = true;
        own.mName = name;
        own.mPlayer = 0;
        own.mIsReady = true;
        own.mType = kPlayerTypeHuman;
        gResource->GetString(kStringComputerName, name);
        computer.mField_34 = false;
        computer.mColor = 1;
        computer.mName = name;
        computer.mPlayer = 1;
        computer.mIsReady = true;
        computer.mType = kPlayerTypeComputer;
        nobody.mPlayer = kPlayerTypeClosed;
        EEGameOptions::DAT_0091881c.mField_408 = false;
        EEGameOptions::DAT_0091881c.mPlayers[own.mPlayer] = own;
        EEGameOptions::DAT_0091881c.mPlayers[computer.mPlayer] = computer;
        EEPlayerOptions *player = &EEGameOptions::DAT_0091881c.mPlayers[2];
        for (U32 i = 2; i < kNumPlayerOptions; i++, player++)
            *player = nobody;
        EEGameOptions::DAT_0091881c.mLock->WriteUnlock();

        UIEvent *event = new EEUIELEActivateSinglePlayer;

        manager->GetFormByID(kFormGameSetup)->SetFormOpenEvent(event);
        event->Dereference();
        delete DAT_0091984c;
        DAT_0091984c = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
        ((EEServer *)DAT_0091984c)->StartThreads();
        ((EEServer *)DAT_0091984c)->mNumStartLoadingResponses = 0;
        DAT_0091984c->ProcessLocalUserInput(
            new NEMClientConnectionRequest(own.mName, DAT_00913260, DAT_00919868, false), kNESlotAll);
    } else {
        LESS_INLINING_4; LESS_INLINING_4;
        gResource->GetString(kStringInvalidName, name);
        gUIManager->FUN_0065c6a9(name, 1, 0, NULL, true);
        EEGameOptions::DAT_0091881c.mLock->WriteUnlock();
    }
    return 0;
}

S32 EEUIESPEMainMenu::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetManager()->Pop();
    return 0;
}

S32 EEUIEEEEMainMenu::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetManager()->Pop();
    return 0;
}
