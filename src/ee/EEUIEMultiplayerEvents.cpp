// The events of the form for games with others. The original has them in "UI Events\", but the file's name isn't known.
#include "EEUIEMultiplayerEvents.h"

#include "../lle/GEText.h"
#include "../lle/NEProtocol.h"
#include "../lle/NESynchronousServer.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIForm.h"
#include "../lle/UIListBox.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EEAFindGames.h"
#include "EEAJoinOrHostAGame.h"
#include "EEClient.h"
#include "EEUIEvents.h"
#include "EEUIEWNCUAOpenScreen.h"
#include "EEUIManager.h"
#include "EEUITriggerEvent.h"
#include "EEUserInterface.h"
#include "EEWonNet.h"
#include "EmpireEarth.h"
#include "WONCDKey.h"
#ifdef PORT
#include "../../port/network/Network.h"
#endif

// The forms, the controls and their groups, and the texts (our names)
const U32 kFormNewAccount = 0x24;
const U32 kNameLabel = 1;
const U32 kName = 2;
const U32 kJoin = 3;
const U32 kJoinAddress = 4;
const U32 kHost = 5;
const U32 kPlayInLobby = 6;
const U32 kGamesLabel = 7;
const U32 kGames = 9;
const U32 kStart = 10;
const U32 kMainMenu = 11;
const U32 kGameName = 13;
const U32 kShowAddress = 16;
const U32 kAddress = 18;
const U32 kAccount = 20;
const U32 kPassword = 22;
const U32 kNewAccount = 23;
const U32 kMailPassword = 26;
const U32 kKeepPassword = 28;
const U32 kGroupHost = 1;
const U32 kGroupAddress = 2;
const U32 kGroupLobby = 3;
const S32 kStringSignIn = 0x75ff;
const S32 kStringHost = 0x7612;
const S32 kStringJoin = 0x7613;
const S32 kStringNoLobby = 0x76d0;
const S32 kStringWrongKey = 0x7717;
const S32 kStringTypeKey = 0x7719;
const S32 kStringTypeAccount = 0x7c79;
const S32 kRootLocalMachine = 2;                // of the registry, for WON's library

// where the registry has the CD keys: WON's library has it in the original, which isn't in our sources
const char *DAT_008bad60 = "SOFTWARE\\Sierra\\CDKeys";

UString DAT_008cf538("");

static const char *DAT_008a0590 = "EmpireEarth";
static bool DAT_008cf548;                       // the lobby is to be asked for a newer game, once there is a key

#ifdef PORT
// In the list of the internet's games the first line is for one's own (EEAFindGames)
static bool HostsOverInternet(UIForm *form)
{
    U32 selection;

    return ((UIRadioButton *)form->GetControl(kPlayInLobby))->GetIsChecked()
        && ((UIListBox<UWideString> *)form->GetControl(kGames))->GetCurrentSelection(selection) == 0 && selection == 0;
}
#endif

S32 EEUIEMSStartGame::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    U32 selection;

    if (mTimer->GetIsRunning()) {
        if (mTimer->Poll() <= 0)
            goto done;
        mTimer->Stop();
        mTimer->Start();
    } else
        mTimer->Start();
#ifdef PORT
    if (((UIRadioButton *)form->GetControl(kHost))->GetIsChecked() || HostsOverInternet(form)) {
#else
    if (((UIRadioButton *)form->GetControl(kHost))->GetIsChecked()) {
#endif
        EEAction *action = new EEAJoinOrHostAGame(
            EEAJoinOrHostAGame::kHost, UWideString(((UIEditBox *)form->GetControl(kName))->GetText(0)),
            UWideString(((UIEditBox *)form->GetControl(kGameName))->GetText(0)));

        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
#ifdef PORT
    } else if (((UIRadioButton *)form->GetControl(kJoin))->GetIsChecked()
               || ((UIRadioButton *)form->GetControl(kPlayInLobby))->GetIsChecked()) {
#else
    } else if (((UIRadioButton *)form->GetControl(kJoin))->GetIsChecked()) {
#endif
        if (((UIListBox<UWideString> *)form->GetControl(kGames))->GetCurrentSelection(selection) == 0) {
            EEAction *action = new EEAJoinOrHostAGame(
                EEAJoinOrHostAGame::kJoinDetected,
                UWideString(((UIEditBox *)form->GetControl(kName))->GetText(0)),
                UWideString(((UIListBox<UWideString> *)form->GetControl(kGames))->GetData(selection)));

            gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
        }
    } else if (((UIRadioButton *)form->GetControl(kJoinAddress))->GetIsChecked()) {
        EEAction *action = new EEAJoinOrHostAGame(
            EEAJoinOrHostAGame::kJoinAddress, UWideString(((UIEditBox *)form->GetControl(kName))->GetText(0)),
            UWideString(((UIEditBox *)form->GetControl(kAddress))->GetText(0)));

        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
    } else if (DAT_00919850 != NULL) {
        DAT_00919850->FUN_004c91a3(((UIEditBox *)form->GetControl(kAccount))->GetText(0),
                                   ((UIEditBox *)form->GetControl(kPassword))->GetText(0));
    } else {
        gResource->GetString(kStringNoLobby, text);
        gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
    }
done:
    return 0;
}

S32 EEUIEMSFormUpdate::ProcessPolledEvent(UIForm *form, UIEntity *)
{
#ifdef PORT
    // what the button does goes by the line that is chosen
    UIButton *button = (UIButton *)form->GetControl(kStart);
    UWideString text;

    gResource->GetString(HostsOverInternet(form) ? kStringHost : kStringJoin, text);
    if (text != button->GetGEText()->GetText())
        button->SetText(text, button->GetGEText()->GetFont());
#endif
    EEAction *action = new EEAFindGames((UIListBox<UWideString> *)form->GetControl(kGames));

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    return 0;
}

S32 EEUIEMSJoinGame::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    EEWonNet *lobby = DAT_00919850;

#ifdef PORT
    NetworkSetInternet(((UIRadioButton *)form->GetControl(kPlayInLobby))->GetIsChecked());
#endif
    DAT_00919850 = NULL;
    delete lobby;
    if (DAT_0091984c == NULL) {
        DAT_0091984c = new EEClient();
        ((EEClient *)DAT_0091984c)->StartThreads();
    }
    DAT_0091984c->SearchForGame(true);

    EEAction *action = new EEAFindGames((UIListBox<UWideString> *)form->GetControl(kGames));

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    ((UIEPolledEvent *)form->GetFormUpdateEvent())->GetTimer()->Start();
    gResource->GetString(kStringJoin, text);
    ((UIButton *)form->GetControl(kStart))
        ->SetText(text, ((UIButton *)form->GetControl(kStart))->GetGEText()->GetFont());
    form->GetControl(kNameLabel)->SetDisplayMode(kDisplayShown);
    form->GetControl(kName)->SetDisplayMode(kDisplayShown);
    form->GetEntityGroup(kGroupHost)->Disable();
    form->GetEntityGroup(kGroupLobby)->Disable();
    form->GetEntityGroup(kGroupAddress)->Disable();
    form->GetControl(kGames)->SetDisplayMode(kDisplayShown);
    form->GetControl(kGamesLabel)->SetDisplayMode(kDisplayShown);
    form->SetTabStop(kGames);
    return 0;
}

S32 EEUIEMSHostGame::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

#ifdef PORT
    NetworkSetInternet(false);
#endif
    if (DAT_0091984c != NULL)
        DAT_0091984c->SearchForGame(false);

    EEWonNet *lobby = DAT_00919850;

    DAT_00919850 = NULL;
    delete lobby;
    gResource->GetString(kStringHost, text);
    ((UIButton *)form->GetControl(kStart))
        ->SetText(text, ((UIButton *)form->GetControl(kStart))->GetGEText()->GetFont());
    ((UIEPolledEvent *)form->GetFormUpdateEvent())->GetTimer()->Stop();
    form->GetControl(kNameLabel)->SetDisplayMode(kDisplayShown);
    form->GetControl(kName)->SetDisplayMode(kDisplayShown);
    form->GetEntityGroup(kGroupHost)->Enable();
    form->GetEntityGroup(kGroupLobby)->Disable();
    form->GetEntityGroup(kGroupAddress)->Disable();
    form->GetControl(kGames)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kGamesLabel)->SetDisplayMode(kDisplayHidden);
    form->SetTabStop(kGameName);
    return 0;
}

S32 EEUIEMSJoinByIP::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;
    EEWonNet *lobby = DAT_00919850;

    DAT_00919850 = NULL;
    delete lobby;
    form->GetEntityGroup(kGroupHost)->Disable();
    form->GetEntityGroup(kGroupLobby)->Disable();
    form->GetEntityGroup(kGroupAddress)->Enable();
    form->GetControl(kGames)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kGamesLabel)->SetDisplayMode(kDisplayHidden);
    if (DAT_0091984c == NULL) {
        DAT_0091984c = new EEClient();
        ((EEClient *)DAT_0091984c)->StartThreads();
    }
    form->GetControl(kNameLabel)->SetDisplayMode(kDisplayShown);
    form->GetControl(kName)->SetDisplayMode(kDisplayShown);
    DAT_0091984c->SearchForGame(false);
    gResource->GetString(kStringJoin, text);
    ((UIButton *)form->GetControl(kStart))
        ->SetText(text, ((UIButton *)form->GetControl(kStart))->GetGEText()->GetFont());
    ((UIEPolledEvent *)form->GetFormUpdateEvent())->GetTimer()->Stop();
    form->SetTabStop(kAddress);
    return 0;
}

static void FUN_004107aa(const char *text);

S32 EEUIEMSPlaySierra::ProcessEvent(UIForm *form, UIEntity *)
{
#ifdef PORT
    // The lobby is gone. In its place is the list of games at the port's own server, which is like the local network's
    UIEvent *event = new EEUIEMSJoinGame;

    event->ProcessEvent(form, NULL);
    event->Dereference();
    return 0;
#endif
    UWideString text;

    form->GetEntityGroup(kGroupHost)->Disable();
    form->GetEntityGroup(kGroupLobby)->Enable();
    form->GetEntityGroup(kGroupAddress)->Disable();
    form->GetControl(kGames)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kGamesLabel)->SetDisplayMode(kDisplayHidden);
    if (DAT_0091984c != NULL)
        DAT_0091984c->SearchForGame(false);
    form->GetControl(kNameLabel)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kName)->SetDisplayMode(kDisplayHidden);
    gResource->GetString(kStringSignIn, text);
    ((UIButton *)form->GetControl(kStart))
        ->SetText(text, ((UIButton *)form->GetControl(kStart))->GetGEText()->GetFont());
    ((UIEPolledEvent *)form->GetFormUpdateEvent())->GetTimer()->Stop();
    form->SetTabStop(kPassword);
    if (DAT_00919850 == NULL) {
        DAT_00919850 = new EEWonNet();
        DAT_008cf548 = true;
    }
    if (!DAT_00919850->FUN_00410707()) {
        gResource->GetString(kStringTypeKey, text);
        gUIManager->FUN_0065c634(text, 1, FUN_004107aa, false);
    } else if (DAT_008cf548 == true) {
        DAT_00919850->FUN_004c9e16();
        DAT_008cf548 = false;
    }
    return 0;
}

bool EEWonNet::FUN_00410707()
{
    WONAPI::CDKey key(DAT_008a0590);

    return key.FUN_0068bd70(kRootLocalMachine, DAT_008bad60);
}

static void FUN_004108b1(UPTR);

// The message's callback: a CD key was typed
static void FUN_004107aa(const char *text)
{
    WONAPI::CDKey key(DAT_008a0590);
    UWideString message;
    bool isKey = key.FUN_0068ae30(text);

    if (!isKey) {
        gResource->GetString(kStringWrongKey, message);
        gUIManager->FUN_0065c6a9(message, 1, 0, FUN_004108b1, true);
    } else {
        key.FUN_0068bc00(kRootLocalMachine, DAT_008bad60);
        if (DAT_008cf548 == true) {
            DAT_00919850->FUN_004c9e16();
            DAT_008cf548 = false;
        }
    }
}

// The message's callback: it was no key, so back to a game in the local network
static void FUN_004108b1(UPTR)
{
    UIEvent *event = new EEUIEMSJoinGame;

    ((UIRadioButton *)gUIManager->GetCurrentForm()->GetControl(kJoin))->Check();
    event->ProcessEvent(gUIManager->GetCurrentForm(), NULL);
    event->Dereference();
}

S32 EEUIEMSMainMenu::ProcessEvent(UIForm *form, UIEntity *)
{
    return form->GetManager()->Pop();
}

S32 EEUIEMSShowIP::ProcessEvent(UIForm *form, UIEntity *)
{
    NEProtocol *protocol = NULL;
    UWideString address;

    NEProtocol::GetProtocol(0, protocol);
    address = protocol->GetLocalAddress(DAT_00918ea8.GetNetworkAdapter());
    ((EEUIManager *)form->GetManager())->FUN_0065c6a9(address, 1, 0, NULL, true);
    return 0;
}

S32 EEUIEMSCreateAccount::ProcessEvent(UIForm *, UIEntity *)
{
    UString name;
    UIEvent *event = new EEUIEWNCUAOpenScreen;

    gUIManager->GetFormByID(kFormNewAccount)->SetFormOpenEvent(event);
    event->Dereference();
    gUIManager->LockUIForCopyData();
    gUIManager->Push(gUIManager->GetFormByID(kFormNewAccount));
    gUIManager->UnlockUIForCopyData();
    return 0;
}

S32 EEUIEMSCloseMultiplayerScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    ((UIEPolledEvent *)form->GetFormUpdateEvent())->GetTimer()->Stop();
    if (DAT_0091984c != NULL)
        DAT_0091984c->SearchForGame(false);
    DAT_00918ea8.SetPlayerName(((UIEditBox *)form->GetControl(kName))->GetText(0));
    DAT_00918ea8.SetHostGameName(((UIEditBox *)form->GetControl(kGameName))->GetText(0));
    DAT_00918ea8.SetSierraUserID(((UIEditBox *)form->GetControl(kAccount))->GetText(0));
    form->GetEntityGroup(kGroupHost)->Disable();
    form->GetEntityGroup(kGroupLobby)->Disable();
    form->GetEntityGroup(kGroupAddress)->Disable();
    // only without the password is anything written
    if (!((UICheckBox *)form->GetControl(kKeepPassword))->GetIsChecked()) {
        DAT_00918ea8.SetWonNetPassword(UString(""));
        DAT_00918ea8.FUN_0052aa81();
    }
    return 0;
}

static void FUN_00410be3(const char *text);

S32 EEUIEMSEmailMeMyPassword::ProcessEvent(UIForm *, UIEntity *)
{
    UWideString text;

    gResource->GetString(kStringTypeAccount, text);
    gUIManager->FUN_0065c634(text, 1, FUN_00410be3, false);
    return 0;
}

// The message's callback: whose password
static void FUN_00410be3(const char *text)
{
    DAT_00919850->FUN_004c676d(text);
}

S32 EEUIEMSOpenMultiplayerScreen::ProcessEvent(UIForm *form, UIEntity *)
{
    UWideString text;

#ifdef PORT
    NetworkSetInternet(((UIRadioButton *)form->GetControl(kPlayInLobby))->GetIsChecked());
#endif
    FUN_00410fe0(new EEUIEMSMainMenu, form->GetControl(kMainMenu), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEMSHostGame, form->GetControl(kHost), kTriggerChecked);
    FUN_00410fe0(new EEUIEMSJoinGame, form->GetControl(kJoin), kTriggerChecked);
    FUN_00410fe0(new EEUIEMSJoinByIP, form->GetControl(kJoinAddress), kTriggerChecked);
    FUN_00410fe0(new EEUIEMSPlaySierra, form->GetControl(kPlayInLobby), kTriggerChecked);
    FUN_00410fe0(new EEUIEMSShowIP, form->GetControl(kShowAddress), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEMSCreateAccount, form->GetControl(kNewAccount), kTriggerButtonUp);
    FUN_00410fe0(new EEUIEMSEmailMeMyPassword, form->GetControl(kMailPassword), kTriggerButtonUp);

    UIEvent *start = new EEUIEMSStartGame;

    form->GetControl(kStart)->SetTriggerEvent(kTriggerButtonUp, start);
    form->GetControl(kGames)->SetTriggerEvent(kTriggerDoublePressed, start);
    form->GetControl(kGameName)->SetTriggerEvent(kTriggerEnter, start);
    form->GetControl(kPassword)->SetTriggerEvent(kTriggerEnter, start);
    start->Dereference();

    UIEvent *close = new EEUIEMSCloseMultiplayerScreen;

    form->SetFormCloseEvent(close);
    close->Dereference();

    UIEvent *update = new EEUIEMSFormUpdate;

    form->SetFormUpdateEvent(update);
    update->Dereference();
    ((UIEditBox *)form->GetControl(kName))->SetText(DAT_00918ea8.GetPlayerName());
    ((UIEditBox *)form->GetControl(kGameName))->SetText(DAT_00918ea8.GetHostGameName());
    ((UIEditBox *)form->GetControl(kAccount))->SetText(DAT_00918ea8.GetSierraUserID());
    if (DAT_0091984c != NULL) {
        if (DAT_0091984c->IsClient())
            ((EEClient *)DAT_0091984c)->Disconnect();
        else
            ((NESynchronousServer *)DAT_0091984c)->AllowNewPlayers(false);
    }

    EEWonNet *lobby = DAT_00919850;

    DAT_00919850 = NULL;
    delete lobby;
    gResource->GetString(kStringJoin, text);
    ((UIButton *)form->GetControl(kStart))
        ->SetText(text, ((UIButton *)form->GetControl(kStart))->GetGEText()->GetFont());
    DAT_0091984c->SearchForGame(true);

    EEAction *action = new EEAFindGames((UIListBox<UWideString> *)form->GetControl(kGames));

    gUserInterfaceThread->FUN_0066192f(action);
    action->Dereference();
    ((UIEPolledEvent *)form->GetFormUpdateEvent())->GetTimer()->Start();
    ((UIEditBox *)form->GetControl(kPassword))->SetText(UWideString(DAT_008cf538));
    ((UICheckBox *)form->GetControl(kKeepPassword))->SetChecked(DAT_00918ea8.GetWonNetPassword().GetLength() > 0);
    return 0;
}

void FUN_00410fe0(UIEvent *event, UIControl *control, U32 trigger)
{
    control->SetTriggerEvent(trigger, event);
    event->Dereference();
}
