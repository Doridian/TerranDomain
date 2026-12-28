// The events of the forms of WON's lobby. The original has them in "UI Events\", but the files' names aren't known.
#include "EEUIEWonNetEvents.h"

#include "../lle/GEText.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/UIButton.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIEntityGroup.h"
#include "../lle/UIForm.h"
#include "../lle/UIListBox.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EEAJoinOrHostAGame.h"
#include "EEUICWonNetGamesBox.h"
#include "EEUICWonNetRoomsBox.h"
#include "EEUICWonNetStatBox.h"
#include "EEUIEWNCUAOpenScreen.h"
#include "EEUIEWNSSOpenScreen.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUITriggerEvent.h"
#include "EEWonNet.h"
#include "EEWonNetAvailableGameFormManager.h"
#include "EmpireEarth.h"

#include <stdlib.h>
#include <string.h>

// The forms, their controls and groups, and the texts (our names)
const U32 kFormGames = 32;
const U32 kFormChangeAccount = 37;

const U32 kGamesAccount = 2;                    // a room's games and who is there
const U32 kGamesRoom = 4;
const U32 kGamesJoin = 5;
const U32 kGamesHost = 6;
const U32 kGamesPlayers = 8;
const U32 kGamesList = 13;
const U32 kGamesChat = 16;
const U32 kGamesStart = 17;
const U32 kGamesBack = 18;
const U32 kGamesName = 24;
const U32 kGamesPassword = 27;
const U32 kGamesHasPassword = 28;
const U32 kGamesPasswordAgain = 29;
const U32 kGamesPasswordLabel = 30;
const U32 kGamesPasswordAgainLabel = 31;
const U32 kGamesFilterFirst = 32;               // three of them
const U32 kGamesGroupJoin = 1;
const U32 kGamesGroupHost = 2;

const U32 kRoomsAccount = 2;                    // the rooms
const U32 kRoomsList = 6;
const U32 kRoomsJoin = 7;
const U32 kRoomsBack = 8;
const U32 kRoomsUpdateAccount = 9;
const U32 kRoomsText = 14;
const U32 kRoomsPlayers = 16;

const U32 kAccountName = 2;                     // a new account
const U32 kAccountPassword = 4;
const U32 kAccountPasswordAgain = 6;
const U32 kAccountUnknown8 = 8;
const U32 kAccountUnknown10 = 10;
const U32 kAccountUnknown12 = 12;
const U32 kAccountSubmit = 13;
const U32 kAccountCancel = 14;

const U32 kChangePassword = 2;                  // changing it
const U32 kChangePasswordAgain = 4;
const U32 kChangeUnknown6 = 6;
const U32 kChangeUnknown7 = 7;
const U32 kChangeSubmit = 8;
const U32 kChangeCancel = 9;

const U32 kServers = 1;                         // the choice of a server
const U32 kServersOk = 2;
const U32 kServersCancel = 3;

const S32 kStringNameWrong = 0x2715;
const S32 kStringTypePassword = 0x75fd;
const S32 kStringHost = 0x7612;
const S32 kStringJoin = 0x7613;
const S32 kStringPasswordsDiffer = 0x76d4;
const S32 kStringCantJoin = 0x8023;

static U32 DAT_00941398;                        // when the player last made or joined a game
static U32 DAT_0094139c;                        // when the rooms were last shown
static U32 DAT_009413a0;                        // when the player last went to a room

static void FUN_005d9b20(const char *password);
static S32 FUN_005da63a(UIForm *form);

// --- a room's games and who is there -------------------------------------------------

S32 EEUIEWNAGUpdateForm::ProcessEvent(UIForm *, UIEntity *)
{
    if (EEWonNetAvailableGameFormManager::FUN_00662edf()->GetTimer()->Poll() != 0
        && DAT_00919850->mUnknown180 != 0xffff) {
        DAT_00919850->FUN_004c8f0a(NULL);
        DAT_00919850->FUN_004c8ccf();
    }
    return 0;
}

S32 EEUIEWNAGActivateForm::ProcessEvent(UIForm *form, UIEntity *)
{
    TMPoll *timer = EEWonNetAvailableGameFormManager::FUN_00662edf()->GetTimer();

    if (!timer->GetIsRunning())
        timer->Start();
    if (form->GetFormUpdateEvent() == NULL) {
        UIEvent *event = new EEUIEWNAGUpdateForm;

        form->SetFormUpdateEvent(event);
        event->Dereference();
        DAT_00919850->FUN_004c8f0a((UIListBox<UWideString> *)form->GetControl(kGamesPlayers));
        DAT_00919850->FUN_004c8ccf();
    }
    return 0;
}

S32 EEUIEWNAGBack::ProcessEvent(UIForm *form, UIEntity *)
{
    DAT_00919850->FUN_004ca0fa();
    return form->GetManager()->Pop();
}

// The password's boxes are for a game that is to have one
S32 EEUIEWNAGCheckPassword::ProcessEvent(UIForm *form, UIEntity *)
{
    UIEditBox *password = (UIEditBox *)form->GetControl(kGamesPassword);
    UICheckBox *hasPassword = (UICheckBox *)form->GetControl(kGamesHasPassword);
    UIEditBox *passwordAgain = (UIEditBox *)form->GetControl(kGamesPasswordAgain);
    UITextLabel *label = (UITextLabel *)form->GetControl(kGamesPasswordLabel);
    UITextLabel *labelAgain = (UITextLabel *)form->GetControl(kGamesPasswordAgainLabel);

    if (hasPassword->GetIsChecked()) {
        password->DeleteText();
        passwordAgain->DeleteText();
        label->SetDisplayMode(kDisplayShown);
        labelAgain->SetDisplayMode(kDisplayShown);
        password->SetDisplayMode(kDisplayShown);
        passwordAgain->SetDisplayMode(kDisplayShown);
        form->SetTabbing(true);
        form->SetTabStop(kGamesPassword);
    } else {
        label->SetDisplayMode(kDisplayHidden);
        labelAgain->SetDisplayMode(kDisplayHidden);
        password->SetDisplayMode(kDisplayHidden);
        passwordAgain->SetDisplayMode(kDisplayHidden);
    }
    return 0;
}

S32 EEUIEWNAGClickGameFilter::ProcessEvent(UIForm *, UIEntity *)
{
    if (DAT_00919850 != NULL)
        DAT_00919850->FUN_004c8ccf();
    return 0;
}

S32 EEUIEWNAGCloseForm::ProcessEvent(UIForm *, UIEntity *)
{
    TMPoll *timer = EEWonNetAvailableGameFormManager::FUN_00662edf()->GetTimer();

    if (timer->GetIsRunning() == true)
        timer->Stop();
    return 0;
}

S32 EEUIEWNAGDeactivateForm::ProcessEvent(UIForm *, UIEntity *)
{
    TMPoll *timer = EEWonNetAvailableGameFormManager::FUN_00662edf()->GetTimer();

    if (timer->GetIsRunning() == true)
        timer->Stop();
    gUIManager->GetCurrentForm()->SetFormUpdateEvent(NULL);
    return 0;
}

// Starts a message to that player
S32 EEUIEWNAGDoubleclickUser::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString name;
    UWideString text;
    UIListBox<UWideString> *players = (UIListBox<UWideString> *)form->GetControl(kGamesPlayers);
    U32 selection;

    if (players->GetCurrentSelection(selection) == 0) {
        name = UWideString(players->GetData(selection));
        if (FUN_004031e8(name)) {
            UIEditBox *chat = (UIEditBox *)form->GetControl(kGamesChat);

            chat->DeleteText();
            text = UWideString("/t \"");
            text += name;
            text += UWideString("\" ");
            chat->SetText(text);
            form->SetTabbing(true);
            form->SetTabStop(kGamesChat);
            chat->SetCaretLocation(text.GetLength(), 0);
        }
    }
    return 0;
}

// (our name)
static inline void AskPassword(const UWideString &text)
{
    gUIManager->FUN_0065c634(text, 1, FUN_005d9b20, true);
}

// Not twice in five seconds
S32 EEUIEWNAGHostOrJoinGame::ProcessEvent(UIForm *form, UIEntity *)
{
    U32 selection;
    UWideString text;
    U32 time = TMGetTime();

    if (time - DAT_00941398 > 5000) {
        DAT_00941398 = time;
        if (form->GetEntityGroup(kGamesGroupHost)->GetIsEnabled()) {
            UIEditBox *name = (UIEditBox *)form->GetControl(kGamesName);
            UIEditBox *password = (UIEditBox *)form->GetControl(kGamesPassword);
            UICheckBox *hasPassword = (UICheckBox *)form->GetControl(kGamesHasPassword);
            UIEditBox *passwordAgain = (UIEditBox *)form->GetControl(kGamesPasswordAgain);

            if (hasPassword->GetIsChecked() && strcmp(password->GetText(0), "") != 0) {
                if (strcmp(password->GetText(0), passwordAgain->GetText(0)) == 0) {
                    if (FUN_004031e8(name->GetText(0)))
                        DAT_00919850->FUN_004c6e58(name->GetLine(0), password->GetLine(0));
                    else {
                        gResource->GetString(kStringNameWrong, text);
                        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                    }
                } else {
                    gResource->GetString(kStringPasswordsDiffer, text);
                    gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                }
            } else if (FUN_004031e8(name->GetLine(0)))
                DAT_00919850->FUN_004c6e58(name->GetLine(0), NULL);
            else {
                gResource->GetString(kStringNameWrong, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
            }
        } else {
            EEUICWonNetGamesBox *games = (EEUICWonNetGamesBox *)form->GetControl(kGamesList);

            if (games->GetCurrentSelection(selection) == 0) {
                if (games->FUN_005d9aef(selection)) {
                    gResource->GetString(kStringCantJoin, text);
                    gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                    DAT_00941398 = 0;
                } else if (games->FUN_005d9abe(selection)) {
                    gResource->GetString(kStringTypePassword, text);
                    AskPassword(text);
                } else
                    DAT_00919850->FUN_004c8091(games->FUN_005d9a5a(selection), NULL);
            }
        }
    }
    return 0;
}

// The message's callback
static void FUN_005d9b20(const char *password)
{
    U32 selection;
    EEUICWonNetGamesBox *games =
        dynamic_cast<EEUICWonNetGamesBox *>(gUIManager->GetFormByID(kFormGames)->GetControl(kGamesList));

    if (games->GetCurrentSelection(selection) == 0)
        DAT_00919850->FUN_004c8091(games->FUN_005d9a5a(selection), password);
}

S32 EEUIEWNAGSendChat::ProcessEvent(UIForm *form, UIEntity *)
{
    UIEditBox *chat = (UIEditBox *)form->GetControl(kGamesChat);
    UWideString typed(chat->GetLine(0));
    UWideString text;

    if (DAT_00919850 != NULL) {
        if (typed.GetLength() > 0) {
            text = ": ";
            text += typed;
            DAT_00919850->FUN_004cab2a(text);
        }
        chat->DeleteText();
    }
    return 0;
}

S32 EEUIEWNAGToggleHostScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    form->GetEntityGroup(kGamesGroupHost)->Enable();
    form->GetEntityGroup(kGamesGroupJoin)->Disable();
    gResource->GetString(kStringHost, text);
    ((UIButton *)form->GetControl(kGamesStart))
        ->SetText(text, ((UIButton *)form->GetControl(kGamesStart))->GetGEText()->GetFont());
    ((UICheckBox *)form->GetControl(kGamesHasPassword))->SetChecked(false);
    form->SetTabStop(kGamesName);

    UIEditBox *name = (UIEditBox *)form->GetControl(kGamesName);

    name->SetCaretLocation(UWideString(name->GetLine(0)).GetLength(), 0);
    return 0;
}

S32 EEUIEWNAGToggleJoinScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    form->GetEntityGroup(kGamesGroupJoin)->Enable();
    form->GetEntityGroup(kGamesGroupHost)->Disable();
    gResource->GetString(kStringJoin, text);
    ((UIButton *)form->GetControl(kGamesStart))
        ->SetText(text, ((UIButton *)form->GetControl(kGamesStart))->GetGEText()->GetFont());
    form->SetTabStop(kGamesChat);
    return 0;
}

S32 EEUIEWNAGOpenScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    FUN_00410fe0(new EEUIEWNAGBack, form->GetControl(kGamesBack), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNAGToggleHostScreen, form->GetControl(kGamesHost), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNAGToggleJoinScreen, form->GetControl(kGamesJoin), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNAGHostOrJoinGame, form->GetControl(kGamesStart), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNAGHostOrJoinGame, form->GetControl(kGamesName), kTriggerEnter);
    FUN_00410fe0(new EEUIEWNAGHostOrJoinGame, form->GetControl(kGamesList), kTriggerDoublePressed);
    FUN_00410fe0(new EEUIEWNAGDoubleclickUser, form->GetControl(kGamesPlayers), kTriggerDoublePressed);
    FUN_00410fe0(new EEUIEWNAGCheckPassword, form->GetControl(kGamesHasPassword), kTriggerChecked);
    FUN_00410fe0(new EEUIEWNAGCheckPassword, form->GetControl(kGamesHasPassword), kTriggerUnchecked);
    FUN_00410fe0(new EEUIEWNAGClickGameFilter, form->GetControl(kGamesFilterFirst), kTriggerChecked);
    FUN_00410fe0(new EEUIEWNAGClickGameFilter, form->GetControl(kGamesFilterFirst), kTriggerUnchecked);
    FUN_00410fe0(new EEUIEWNAGClickGameFilter, form->GetControl(kGamesFilterFirst + 1), kTriggerChecked);
    FUN_00410fe0(new EEUIEWNAGClickGameFilter, form->GetControl(kGamesFilterFirst + 1), kTriggerUnchecked);
    FUN_00410fe0(new EEUIEWNAGClickGameFilter, form->GetControl(kGamesFilterFirst + 2), kTriggerChecked);
    FUN_00410fe0(new EEUIEWNAGClickGameFilter, form->GetControl(kGamesFilterFirst + 2), kTriggerUnchecked);

    UIEvent *activate = new EEUIEWNAGActivateForm;

    form->SetFormActivateEvent(activate);
    activate->Dereference();

    UIEvent *deactivate = new EEUIEWNAGDeactivateForm;

    form->SetFormDeactivateEvent(deactivate);
    deactivate->Dereference();

    UIEvent *close = new EEUIEWNAGCloseForm;

    form->SetFormCloseEvent(close);
    close->Dereference();

    UIEvent *chat = new EEUIEWNAGSendChat;

    form->GetControl(kGamesChat)->SetTriggerEvent(kTriggerEnter, chat);
    chat->Dereference();
    form->GetEntityGroup(kGamesGroupJoin)->Enable();
    form->GetEntityGroup(kGamesGroupHost)->Disable();
    ((UIRadioButton *)form->GetControl(kGamesJoin))->Check();
    gResource->GetString(kStringJoin, text);
    ((UIButton *)form->GetControl(kGamesStart))
        ->SetText(text, ((UIButton *)form->GetControl(kGamesStart))->GetGEText()->GetFont());
    form->SetTabbing(true);
    form->SetTabStop(kGamesChat);

    UITextLabel *accountLabel = (UITextLabel *)form->GetControl(kGamesAccount);
    std::string account = FUN_006a17e0(DAT_00919850->mAuthContext->mUserName);

    accountLabel->SetText(UWideString(account.c_str()));

    UITextLabel *roomLabel = (UITextLabel *)form->GetControl(kGamesRoom);
    std::string room = FUN_006a17e0(DAT_00919850->mUnknown74);

    roomLabel->SetText(UWideString(room.c_str()));
    ((UIEditBox *)form->GetControl(kGamesName))->SetText(DAT_00918ea8.GetSierraGameName());
    ((UICheckBox *)form->GetControl(kGamesHasPassword))->SetChecked(false);
    return 0;
}

// --- the lobby's rooms ---------------------------------------------------------------

// Every ten seconds, or when they have changed
S32 EEUIEWNARUpdateForm::ProcessEvent(UIForm *form, UIEntity *)
{
    if (DAT_00919850 != NULL
        && (TMGetTime() - DAT_0094139c > 10000 || DAT_00919850->mUnknown18c == true)) {
        DAT_0094139c = TMGetTime();

        UITextLabel *text = dynamic_cast<UITextLabel *>(form->GetControl(kRoomsText));
        UITextLabel *players = dynamic_cast<UITextLabel *>(form->GetControl(kRoomsPlayers));
        EEUICWonNetRoomsBox *rooms = dynamic_cast<EEUICWonNetRoomsBox *>(form->GetControl(kRoomsList));

        DAT_00919850->FUN_004cb21a(rooms, players, text);
    }
    return 0;
}

S32 EEUIEWNARActivateForm::ProcessEvent(UIForm *form, UIEntity *)
{
    if (form->GetFormUpdateEvent() == NULL) {
        UIEvent *event = new EEUIEWNARUpdateForm;

        form->SetFormUpdateEvent(event);
        event->Dereference();
    }
    if (DAT_00919850 != NULL) {
        UITextLabel *text = dynamic_cast<UITextLabel *>(form->GetControl(kRoomsText));
        UITextLabel *players = dynamic_cast<UITextLabel *>(form->GetControl(kRoomsPlayers));
        EEUICWonNetRoomsBox *rooms = dynamic_cast<EEUICWonNetRoomsBox *>(form->GetControl(kRoomsList));

        DAT_00919850->FUN_004cb21a(rooms, players, text);
    }
    return 0;
}

S32 EEUIEWNARDeactivateForm::ProcessEvent(UIForm *, UIEntity *)
{
    gUIManager->GetCurrentForm()->SetFormUpdateEvent(NULL);
    return 0;
}

S32 EEUIEWNARDoubleClickRoom::ProcessEvent(UIForm *form, UIEntity *)
{
    return FUN_005da63a(form);
}

// Goes to the room that is chosen
static S32 FUN_005da63a(UIForm *form)
{
    UWideString name;
    U32 selection;

    if (((EEUICWonNetRoomsBox *)form->GetControl(kRoomsList))->GetCurrentSelection(selection) == 0) {
        name = ((EEUICWonNetRoomsBox *)form->GetControl(kRoomsList))->GetData(selection).mUnknown0;
        if (DAT_00919850 != NULL)
            DAT_00919850->FUN_004c881c(name, NULL);
    }
    return 0;
}

S32 EEUIEWNARClickUpdateAccount::ProcessEvent(UIForm *, UIEntity *)
{
    UString unused;
    UIEvent *event = new EEUIEWNMUAOpenScreen;

    gUIManager->GetFormByID(kFormChangeAccount)->SetFormOpenEvent(event);
    event->Dereference();
    gUIManager->LockUIForCopyData();
    gUIManager->Push(gUIManager->GetFormByID(kFormChangeAccount));
    gUIManager->UnlockUIForCopyData();
    DAT_00919850->FUN_004ca2e5();
    return 0;
}

// Not twice in five seconds
S32 EEUIEWNARJoinRoom::ProcessEvent(UIForm *form, UIEntity *)
{
    U32 time = TMGetTime();

    if (time - DAT_009413a0 > 5000) {
        DAT_009413a0 = time;
        FUN_005da63a(form);
    }
    return 0;
}

S32 EEUIEWNARBack::ProcessEvent(UIForm *form, UIEntity *)
{
    return form->GetManager()->Pop();
}

S32 EEUIEWNAROpenScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    FUN_00410fe0(new EEUIEWNARBack, form->GetControl(kRoomsBack), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNARJoinRoom, form->GetControl(kRoomsJoin), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNARDoubleClickRoom, form->GetControl(kRoomsList), kTriggerDoublePressed);
    FUN_00410fe0(new EEUIEWNARDoubleClickRoom, form->GetControl(kRoomsList), kTriggerEnter);

    UIEvent *activate = new EEUIEWNARActivateForm;

    form->SetFormActivateEvent(activate);
    activate->Dereference();

    UIEvent *deactivate = new EEUIEWNARDeactivateForm;

    form->SetFormDeactivateEvent(deactivate);
    deactivate->Dereference();
    FUN_00410fe0(new EEUIEWNARClickUpdateAccount, form->GetControl(kRoomsUpdateAccount), kTriggerButtonUp);

    UITextLabel *accountLabel = (UITextLabel *)form->GetControl(kRoomsAccount);
    std::string account = FUN_006a17e0(DAT_00919850->GetAuthContext()->mUserName);

    accountLabel->SetText(UWideString(account.c_str()));
    if (DAT_00919850 != NULL)
        DAT_00919850->FUN_004c5b24();
    DAT_0094139c = TMGetTime();
    return 0;
}

// --- a new account -------------------------------------------------------------------

S32 EEUIEWNCUASubmit::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString name;
    UWideString password;
    UWideString passwordAgain;
    UWideString unknown10;
    UWideString unknown8;
    UWideString text;

    name = ((UIEditBox *)form->GetControl(kAccountName))->GetText(0);
    password = ((UIEditBox *)form->GetControl(kAccountPassword))->GetText(0);
    passwordAgain = ((UIEditBox *)form->GetControl(kAccountPasswordAgain))->GetLine(0);
    unknown10 = ((UIEditBox *)form->GetControl(kAccountUnknown10))->GetLine(0);
    unknown8 = ((UIEditBox *)form->GetControl(kAccountUnknown8))->GetLine(0);

    bool unknown12 = ((UICheckBox *)form->GetControl(kAccountUnknown12))->GetIsChecked();

    if (password == passwordAgain)
        DAT_00919850->FUN_004c7a9b(name, password, unknown10, unknown8, unknown12);
    else {
        gResource->GetString(kStringPasswordsDiffer, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
    return 0;
}

S32 EEUIEWNCUACancel::ProcessEvent(UIForm *form, UIEntity *)
{
    return form->GetManager()->Pop();
}

S32 EEUIEWNCUAOpenScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    FUN_00410fe0(new EEUIEWNCUACancel, form->GetControl(kAccountCancel), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNCUASubmit, form->GetControl(kAccountSubmit), kTriggerButtonUp);
    return 0;
}

// --- changing the account ------------------------------------------------------------

S32 EEUIEWNMUASubmit::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString password;
    UWideString passwordAgain;
    UWideString unknown6;
    UWideString text;

    password = ((UIEditBox *)form->GetControl(kChangePassword))->GetLine(0);
    passwordAgain = ((UIEditBox *)form->GetControl(kChangePasswordAgain))->GetLine(0);
    unknown6 = ((UIEditBox *)form->GetControl(kChangeUnknown6))->GetLine(0);

    bool unknown7 = ((UICheckBox *)form->GetControl(kChangeUnknown7))->GetIsChecked();

    if (password == passwordAgain)
        DAT_00919850->FUN_004ca123(password, unknown6, unknown7);
    else {
        gResource->GetString(kStringPasswordsDiffer, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
    return 0;
}

S32 EEUIEWNMUACancel::ProcessEvent(UIForm *form, UIEntity *)
{
    return form->GetManager()->Pop();
}

S32 EEUIEWNMUAOpenScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

    FUN_00410fe0(new EEUIEWNMUACancel, form->GetControl(kChangeCancel), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNMUASubmit, form->GetControl(kChangeSubmit), kTriggerButtonUp);
    return 0;
}

// --- the choice of a server ----------------------------------------------------------

typedef std::list<WONAPI::SmartPtr<WONAPI::DirEntity> > ServerList;

S32 EEUIEWNSSOk::ProcessEvent(UIForm *form, UIEntity *)
{
    ServerList servers(DAT_00919850->mServers);
    ServerList::iterator at;
    U32 selection;

    if (((UIListBox<UWideString> *)form->GetControl(kServers))->GetHasSelection()) {
        ((UIListBox<UWideString> *)form->GetControl(kServers))->GetCurrentSelection(selection);
        if (selection < servers.size()) {
            U32 i = 0;

            for (at = servers.begin(); at != servers.end() && i < selection; ++at, i++)
                ;
            DAT_00919850->FUN_004c60b0((*at)->mDisplayName, (*at)->FUN_006db3d0());
        }
    }
    return 0;
}

S32 EEUIEWNSSCancel::ProcessEvent(UIForm *form, UIEntity *)
{
    return form->GetManager()->Pop();
}

S32 EEUIEWNSSOpenScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    ServerList servers;
    std::wstring name;
    UIListBox<UWideString> *list = (UIListBox<UWideString> *)form->GetControl(kServers);
    UWideString line;
    U32 count = 0;

    FUN_00410fe0(new EEUIEWNSSCancel, form->GetControl(kServersCancel), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNSSOk, form->GetControl(kServersOk), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEWNSSOk, form->GetControl(kServers), kTriggerDoublePressed);
    FUN_00410fe0(new EEUIEWNSSOk, form->GetControl(kServers), kTriggerEnter);
    list->DeleteAllEntries();
    servers = DAT_00919850->mServers;
    for (ServerList::iterator at = servers.begin(); at != servers.end(); ++at) {
        char buffer[1024];

        if ((*at)->mDisplayName.size() > 0)
            name = (*at)->mDisplayName;
        else
            name = (*at)->mName;
        wcstombs(buffer, name.c_str(), sizeof(buffer));
        line = UWideString(buffer);
        list->AppendLine(line);
        count++;
    }
    if (count != 0) {
        if (count == 1)
            list->ChangeSelectionIndex(0, true, false);
    }
    return 0;
}

// --- a player's scores ---------------------------------------------------------------

S32 EEUIEWNSCancel::ProcessEvent(UIForm *, UIEntity *)
{
    gUIManager->Pop();
    return keseOK;
}

S32 EEUIEWNSOpen::ProcessEvent(UIForm *form, UIEntity *)
{
    if (DAT_00919850 != NULL) {
        ((EEUICWonNetStatBox *)form->GetControl(2))->FUN_006485c0();
        ((EEUICWonNetStatBox *)form->GetControl(22))->FUN_006485c0();
    }
    return 0;
}
