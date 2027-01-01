// The events of the form where a game is set up (EEUIELE*), for one player or several: the players' settings, the game's,
// and the choice of a saved game or a scenario. The original has them in "UI Events\", but the files' names aren't known.
//
// What is set goes to all who play as a message, also in a game for one player, whose server is this machine. The form
// shows EEWorld::DAT_00918300.GetGameOptions(), the next game's settings.
#include "../common/Spend.h"
#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/FileSystem.h"
#include "../lle/GEText.h"
#include "../lle/NEMessages.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/UIBackground.h"
#include "../lle/UIBitmap.h"
#include "../lle/UIBlinkingButton.h"
#include "../lle/UICheckBox.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIDualButton.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIFileListBox.h"
#include "../lle/UIForm.h"
#include "../lle/UITextLabel.h"
#include "../lle/UResourceFile.h"
#include "Class_0052aa81.h"
#include "EEARemovePlayer.h"
#include "EEColorTable.h"
#include "EEGameOptions.h"
#include "EEGameVariant.h"
#include "EEMessages.h"
#include "EEPSaveGameHeader.h"
#include "EEServer.h"
#include "EEStartingResources.h"
#include "EETechTree.h"
#include "EEUICPing.h"
#include "EEUIEGameSetupEvents.h"
#include "EEUIELEActivateMultiPlayerClient.h"
#include "EEUIELEActivateMultiPlayerServer.h"
#include "EEUIEvents.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWonNet.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "RandomMapFiles.h"
#include "SavedGames.h"

#include <stdlib.h>
#include <string.h>
#ifdef PORT
#include <random>

#include "../../port/network/Network.h"
#include "../lle/UIControlsTable.h"
#include "EEAAddChatMessage.h"
#endif

// All names of numbers here are ours
const U32 kFormLoad = 4;
const U32 kLoadButton = 1;
const U32 kLoadCancel = 2;
const U32 kFileList = 4;
const U32 kLoadTitle = 6;

const U32 kFormGameSetup = 26;
const U32 kGroupSettings = 1;                   // of the controls, off until the form knows what to show
const U32 kBackgroundSeveral = 0x89;
const U32 kBackgroundSingle = 0xa2;

// The form's controls. Those of a player have one for each, kNumPlayerOptions in a row
enum {
    kChatControl1 = 1,
    kChatControl6 = 6,
    kChatList = 8,
    kChatLine = 9,
    kStart = 10,
    kCancel = 11,
    kReady = 12,
    kMapNameLabel = 28,
    kMapName = 29,
    kPlayerType = 30,
    kPlayerName = 46,
    kTeam = 62,
    kColor = 78,
    kTeamText = 94,
    kColorText = 110,
    kCitizenBonus = 126,
    kCitizenBonusText = 142,
    kPing = 158,
    kGameType = 175,
    kMapSizeLabel = 176,
    kMapSize = 177,
    kMapTypeLabel = 178,
    kMapType = 179,
    kResources = 181,
    kEpochStart = 183,
    kEpochEnd = 185,
    kUnitLimit = 187,
    kWonders = 189,
    kGameTypeText = 194,
    kMapSizeText = 195,
    kMapTypeText = 196,
    kResourcesText = 197,
    kEpochStartText = 198,
    kEpochEndText = 199,
    kUnitLimitText = 200,
    kWondersText = 201,
    kVariant = 205,
    kDifficulty = 207,
    kSpeed = 209,
    kRecordGame = 214,
    kRevealMap = 215,
    kCustomCivs = 216,
    kLockTeams = 217,
    kLockSpeed = 218,
    kCheatCodes = 219,
    kVictory = 220,
    kVariantText = 221,
    kDifficultyText = 222,
    kSpeedText = 223,
    kRecordGameMark = 226,
    kRevealMapMark = 227,
    kCustomCivsMark = 228,
    kLockTeamsMark = 229,
    kLockSpeedMark = 230,
    kCheatCodesMark = 231,
    kVictoryMark = 232,
    kReadyMark = 233,
    kRecordGameText = 249,
    kRevealMapText = 250,
    kCustomCivsText = 251,
    kLockTeamsText = 252,
    kLockSpeedText = 253,
    kCheatCodesText = 254,
    kVictoryText = 255,
    kFileProgress = 256,
    kLagging = 273
};

const U32 kNumPlayersShown = 8;                 // the form has no room for more
#define kNumEpochs (U32)kEpochCount
#define kNoEpoch (U32)kEpochCount              // the line after the last epoch
const U32 kNumCitizenBonuses = 20;
const U32 kNumTeams = 4;
const U32 kNumMapSizes = 6;
const U32 kUnitLimitStep = 50;
const U32 kAllPlayerOptions = 7;                // for what takes an EEPlayerOption

// The rows of dbworld
const U32 kRowUnitLimit = 26;
const U32 kRowCitizenBonus = 48;
const U32 kRowWonders = 77;

const S32 kStringPlayScenario = 0x1baa;
const S32 kStringColorTaken = 0x2713;
const S32 kStringRemovePlayer = 0x2716;
const S32 kStringOnePlayerOnly = 0x2719;
const S32 kStringSameColor = 0x2720;
const S32 kStringNoFile = 0x2723;
const S32 kStringBadFile = 0x2734;
const S32 kStringNotReady = 0x2739;
const S32 kStringFilesOnTheWay = 0x2744;
const S32 kStringNoHuman = 0x274a;
const S32 kStringNoOpponent = 0x274f;
const S32 kStringMapSizes = 0x7404;
const S32 kStringEpochs = 0x75c1;
const S32 kStringOpen = 0x7620;
const S32 kStringComputer = 0x7621;
const S32 kStringClosed = 0x7622;
const S32 kStringObserver = 0x762a;
const S32 kStringNoWonders = 0x7648;
const S32 kStringOneTeam = 0x76cb;

// What can be chosen as the type of a player, which depends on who he is and who asks
enum {
    kTypesOfPlace = 1,                          // open, computer, closed
    kTypesOfOther = 2,                          // him, and those
    kTypesOfOwn = 3,                            // him, an observer
    kTypesOfScenarioPlace = 4,                  // open, computer
    kTypesOfScenarioOther = 5                   // him, and those
};

// How FUN_005ccabc shows something
enum {
    kAsText = 0,
    kAsControl = 1,
    kNotShown = 2
};

static U32 DAT_009411c8[kNumPlayerOptions];     // the types that each place's list has
static U32 DAT_00941208;                        // when the last game was started

static const S32 DAT_008afd3c[] = { 0x763d, 0x7628, 0x763e };           // the difficulties' strings
#ifdef PORT
// With the rules of people, or as they were in the original (EEGameOptions.h)
static void GetDifficultyName(U32 line, UWideString &text)
{
    gResource->GetString(DAT_008afd3c[line % 3], text);
    if (line >= 3)
        text += " (original)";
}
#endif
#ifdef PORT
static const struct { U32 mRule; const char *mName; } kRuleBoxes[] = {
    { kRuleFineTicks, "125 Ticks a Second" },
    { kRuleWeather, "Weather" },
    { kRulePricesByPlace, "Prices by Building" }
};
enum { kRuleCount = sizeof kRuleBoxes / sizeof *kRuleBoxes };
static U32 sRuleBoxes[kRuleCount][3];           // the box, and the mark and the text in its place for who can't change it

void AddRuleBoxes(UIForm *form)
{
    for (U32 i = 0; i < kRuleCount; i++) {
        sRuleBoxes[i][0] = UIControlsTable::AddCopy(form, kCheatCodes, kLockSpeed, i + 1);
        sRuleBoxes[i][1] = UIControlsTable::AddCopy(form, kCheatCodesMark, kLockSpeedMark, i + 1);
        sRuleBoxes[i][2] = UIControlsTable::AddCopy(form, kCheatCodesText, kLockSpeedText, i + 1);
    }
}

static void ShowRules(UIForm *form, U32 level, bool canChange)
{
    for (U32 i = 0; i < kRuleCount; i++) {
        UICheckBox *box = (UICheckBox *)form->GetControl(sRuleBoxes[i][0]);
        UIBitmap *mark = (UIBitmap *)form->GetControl(sRuleBoxes[i][1]);
        UITextLabel *text = (UITextLabel *)form->GetControl(sRuleBoxes[i][2]);
        bool isOn = (level & kRuleBoxes[i].mRule) != 0;

        if (box->GetIsChecked() != isOn)
            box->SetChecked(isOn);
        mark->SetBitmap(isOn ? gUIManager->GetCheckDownOn() : gUIManager->GetCheckDownOff());
        text->SetText(UWideString(kRuleBoxes[i].mName));
        box->SetDisplayMode(canChange ? kDisplayShown : kDisplayHidden);
        mark->SetDisplayMode(canChange ? kDisplayHidden : kDisplayShown);
        text->SetDisplayMode(canChange ? kDisplayHidden : kDisplayShown);
    }
}
#endif
static const S32 DAT_008afd5c[] = { 0x77c0, 0x7a16, 0x77c1, 0x7be1 };   // the speeds'
static const S32 DAT_008afd6c[] = { 0x7a1a, 0x7a1c, 0x7a1b };           // the lines of the game's type

// The color that each place begins with
static const U32 DAT_008a55f0[kNumPlayerOptions] = { 0, 1, 4, 9, 2, 15, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15 };

static void FUN_005cc14a(EEPlayerOptions &player, EEPlayerOptions &host, U32 option);
static S32 FUN_005cb5df(const UString &directory, const UString &extension, UString &name, U32 gameType);
static void FUN_005cc757(EEPlayerOptions &player, EEPlayerOptions &host);
static void FUN_005cc8a5(U32 types, EEPlayerOptions &player, UIComboBox *list);
static void FUN_005cca06(U32 types, EEPlayerOptions &player, UIComboBox *list);
static void FUN_005ccabc(U32 player, U32 ready, U32 team, U32 color, U32 citizenBonus);
static void FUN_005ccca7(EEPlayerOptions &player, EEPlayerOptions &host);
static void FUN_005ccee2(EEPlayerOptions &player, EEPlayerOptions &host);
static void FUN_005cd0f3(const EEGameOptions &options, const EEPlayerOptions &host);
static void FUN_005cad73(UIForm *form, U32 player);
static void FUN_005cafbd(UIForm *form);
static void FUN_005cb0a4(UIForm *form);
static S32 FUN_005cb9af(EEPSaveGameHeader *header);
static S32 FUN_005cc073(EEPSaveGameHeader *header);
static bool FUN_005c9d54();
static bool FUN_005cabb0(U32 color);
static void FUN_005ca702(UPTR player);
static void FUN_005ca733(UPTR player);
static void FUN_005ce239();
static void FUN_005ce2c4();
static void FUN_005ce77d(UIForm *form);

// The type of a player that a line of his list is
static U32 FUN_005c9268(U32 line, U32 types)
{
    switch (types) {
    case kTypesOfPlace:
        switch (line) {
        case 0:
            return kPlayerTypeOpen;
        case 1:
            return kPlayerTypeComputer;
        case 2:
            return kPlayerTypeClosed;
        }
        break;
    case kTypesOfOther:
        switch (line) {
        case 0:
            return kPlayerTypeHuman;
        case 1:
            return kPlayerTypeOpen;
        case 2:
            return kPlayerTypeComputer;
        case 3:
            return kPlayerTypeClosed;
        }
        break;
    case kTypesOfOwn:
        switch (line) {
        case 0:
            return kPlayerTypeHuman;
        case 1:
            return kPlayerTypeObserver;
        }
        break;
    case kTypesOfScenarioPlace:
        switch (line) {
        case 0:
            return kPlayerTypeOpen;
        case 1:
            return kPlayerTypeComputer;
        }
        break;
    case kTypesOfScenarioOther:
        switch (line) {
        case 0:
            return kPlayerTypeHuman;
        case 1:
            return kPlayerTypeOpen;
        case 2:
            return kPlayerTypeComputer;
        }
        break;
    }
    return 5;
}

// --- choosing a saved game or a scenario -----------------------------------------------

S32 EEUIELECancelLoad::ProcessEvent(UIForm *form, UIEntity *)
{
    form->SetFormOpenEvent(NULL);
    form->GetManager()->Pop();
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    EEWorld::DAT_00918300.GetGameOptions().mGameType = mGameType;
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    FUN_005ce239();
    return 0;
}

S32 EEUIELELoadSavedGame::ProcessEvent(UIForm *, UIEntity *)
{
    UString name;

    if (FUN_005cb5df("Saved Games\\", DAT_00919728, name, kGameTypeSavedGame) == keseOK)
        DAT_00918ea8.mValues.mLastGameFile = name;
    return 0;
}

S32 EEUIELEOpenLoadSavedGame::ProcessEvent(UIForm *form, UIEntity *)
{
    FSFileSpec directory;
    FSPath *path = new FSPath;
    UWideString last;
    UString volume(gStartupVolume);
    UString startDirectory(gStartupDirectory);
    UIForm *load = gUIManager->GetFormByID(kFormLoad);
    U32 index = 0;
    EEServer *server = dynamic_cast<EEServer *>(DAT_0091984c);
    UIFileListBox *list = (UIFileListBox *)load->GetControl(kFileList);

    list->AddValidExtension(DAT_00919728);
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Saved Games\\");
    path->AddDirectory(directory, true);
    list->SetSearchPaths(path);
    list->CreateEntries(1);
    last = DAT_00918ea8.mValues.mLastGameFile;
    if (list->FindString(last, index) == true) {
        list->ChangeSelectionIndex(index, true, false);
        list->SetStartingDisplayLine(index);
    }
    path->Dereference();

    UIEvent *cancel = new EEUIELECancelLoad;

    form->GetControl(kLoadCancel)->SetTriggerEvent(kTriggerButtonUp, cancel);
    cancel->Dereference();

    UIEvent *event = new EEUIELELoadSavedGame;

    form->GetControl(kLoadButton)->SetTriggerEvent(kTriggerButtonUp, event);
    form->GetControl(kFileList)->SetTriggerEvent(kTriggerDoublePressed, event);
    event->Dereference();
    return 0;
}

S32 EEUIELELoadScenarioGame::ProcessEvent(UIForm *, UIEntity *)
{
    UString name;

    if (FUN_005cb5df("Scenarios\\", DAT_00919718, name, kGameTypeScenario) == keseOK)
        DAT_00918ea8.mValues.mLastScenarioFile = name;
    return 0;
}

S32 EEUIELEOpenLoadScenarioGame::ProcessEvent(UIForm *form, UIEntity *)
{
    FSFileSpec directory;
    FSPath *path = new FSPath;
    UWideString title;
    UWideString last;
    UString volume(gStartupVolume);
    UString startDirectory(gStartupDirectory);
    UIForm *load = gUIManager->GetFormByID(kFormLoad);
    U32 index = 0;
    EEServer *server = dynamic_cast<EEServer *>(DAT_0091984c);
    UIFileListBox *list = (UIFileListBox *)load->GetControl(kFileList);

    list->AddValidExtension(DAT_00919718);
    directory.SetVolume(gStartupVolume);
    directory.SetDirectory(gStartupDirectory + "data\\" + "Scenarios\\");
    path->AddDirectory(directory, true);
    list->SetSearchPaths(path);
    list->CreateEntries(1);
    last = DAT_00918ea8.mValues.mLastGameFile;
    if (list->FindString(last, index) == true) {
        list->ChangeSelectionIndex(index, true, false);
        list->SetStartingDisplayLine(index);
    }
    path->Dereference();

    UIEvent *cancel = new EEUIELECancelLoad;

    form->GetControl(kLoadCancel)->SetTriggerEvent(kTriggerButtonUp, cancel);
    cancel->Dereference();

    UIEvent *event = new EEUIELELoadScenarioGame;

    form->GetControl(kLoadButton)->SetTriggerEvent(kTriggerButtonUp, event);
    form->GetControl(kFileList)->SetTriggerEvent(kTriggerDoublePressed, event);
    event->Dereference();
    gResource->GetString(kStringPlayScenario, title);
    ((UITextLabel *)form->GetControl(kLoadTitle))->SetText(title);
    return 0;
}

// --- the players -----------------------------------------------------------------------

S32 EEUIELEChangeCitizenBonus::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    EEPlayerOptions player;
    U32 index;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    if (list->GetCurrentSelection(index) == keseOK) {
        player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[list->GetIndex() - kCitizenBonus];
        if (player.mCivilization - 1 != index) {
            player.mCivilization = index + 1;
            NEMessage *message = new EEMPlayerInformation(kPlayerOptionCivilization, player.mPlayer, player.mCivilization, 0);

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
        }
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 EEUIELECancel::ProcessEvent(UIForm *, UIEntity *)
{
    bool closes = true;

    if (DAT_00919850 != NULL) {
        DAT_00919850->FUN_004ca0f5();
        closes = DAT_00919850->FUN_004c86a0(1);
    }
    if (DAT_0091984c->IsClient())
        DAT_0091984c->ProcessGuaranteedLocalUserInput(new NEMClientDisconnectionNotification(false), kNESlotAll);
    else {
        EEAction *action = new EEARemovePlayer(kNESlotServer, false, false);

        gUserInterfaceThread->FUN_0066192f(action);
        action->Dereference();
    }
    if (closes)
        gUserInterfaceThread->FUN_00661db4(NULL);
    return 0;
}

S32 EEUIELEChat::ProcessEvent(UIForm *, UIEntity *entity)
{
    UWideString line(mName);
    UIEditBox *box = (UIEditBox *)entity;
    UWideString text(box->GetLine(0));

    if (text.GetLength() > 0) {
        line = mName + ": " + text;
        DAT_0091984c->ProcessGuaranteedLocalUserInput(new EEMChat(0, line), kNESlotAll);
    }
    box->DeleteText();
    return 0;
}

S32 EEUIELEStart::ProcessEvent(UIForm *form, UIEntity *)
{
    EEPlayerOptions player;
    Class_004c2fc1 game;
    unsigned char humans = 0;
    unsigned char places = 0;

    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadLock();
    if (FUN_005c9d54()) {
        DAT_00941208 = TMGetTime();
        ((EEServer *)DAT_0091984c)->AllowNewPlayers(false);
        ((EEServer *)DAT_0091984c)->SetGameState(2);
        ((EEServer *)DAT_0091984c)->mNumStartLoadingResponses = 0;
        for (U32 i = 0; i < kNumPlayerOptions; i++) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
            if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
                humans++;
            if (player.mType == kPlayerTypeOpen || player.mType == kPlayerTypeHuman
                || player.mType == kPlayerTypeObserver)
                places++;
        }
        if (DAT_00919850 != NULL) {
            DAT_00919850->FUN_004c9df8(game);
            game.mPlaceCount = places;
            game.mIsOpen = false;
            game.mHumanCount = humans;
            DAT_00919850->FUN_004cb163(game);
        }
        ((EEServer *)DAT_0091984c)->StopPing();
        ((EEServer *)DAT_0091984c)->ResetXfer();
        ((EEServer *)DAT_0091984c)->mLoadingState = 1;
        ((EEServer *)DAT_0091984c)->AllowNewPlayers(false);
#ifdef PORT
        // the original's rand() has only 32768 maps for given settings
        DAT_0091984c->ProcessGuaranteedLocalUserInput(new EEMStartLoading(humans, std::random_device()()), kNESlotAll);
#else
        srand(TMGetTime());
        DAT_0091984c->ProcessGuaranteedLocalUserInput(new EEMStartLoading(humans, rand()), kNESlotAll);
#endif
        DAT_00918ea8.FUN_0052bc48(EEWorld::DAT_00918300.GetGameOptions());
        form->GetControl(kStart)->SetDisplayMode(kDisplayHidden);
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadUnlock();
    return 0;
}

// Whether the game can start; if not, a message says why
static bool FUN_005c9d54()
{
    EEGameOptions saved;
    EEPSaveGameHeader header;
    std::vector<UWideString> problems;
    UWideString text;
    UString fileName;
    UString directory;
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);
    FSFileSpec *file;
    EEPlayerOptions player;
    U32 players = 0;
    U32 humans = 0;
    bool canStart = true;
    S32 i;
    S32 error;

    if (EEWorld::DAT_00918300.GetGameOptions().mGameType != kGameTypeRandomMap) {
        if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame)
            directory = "Saved Games\\";
        else
            directory = "Scenarios\\";
        fileName = EEWorld::DAT_00918300.GetGameOptions().mMapType;

        error = FUN_005408fc(fileName, directory, file);

        if (error == keseOK) {
            header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
            header.mMinor = EEPSaveGameHeader::DAT_0082c910;
            error = header.FUN_0053f60a(file);
            if (error == keseOK) {
                saved = header.mOptions;
                if (!FUN_00541004(saved, EEWorld::DAT_00918300.GetGameOptions(), true, problems, header.mPlayerCount - 1)) {
                    text = "";
                    for (humans = 0; humans < problems.size(); humans++)
                        text += problems[humans] + "\n";
                    gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                    error = kErrorFailed;
                }
            } else {
                gResource->GetString(kStringBadFile, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
            }
        } else {
            gResource->GetString(kStringNoFile, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }
        canStart = error == keseOK;
    } else {
        for (i = 0; i < kNumPlayerOptions; i++) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
            if (player.mType == kPlayerTypeComputer || player.mType == kPlayerTypeHuman) {
                players++;
                if (players > 1 && humans > 0)
                    break;
                if (player.mType == kPlayerTypeHuman)
                    humans++;
            }
        }
        if (players > 1) {
            if (humans < 1) {
                canStart = false;
                gResource->GetString(kStringNoHuman, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
            }
        } else {
            canStart = false;
            if (EEWorld::DAT_00918300.GetGameOptions().mField_408 == true)
                gResource->GetString(kStringOnePlayerOnly, text);
            else
                gResource->GetString(kStringNoOpponent, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }

        bool isTaken[kNumPlayerOptions];

        for (i = 0; i < kNumPlayerOptions; i++)
            isTaken[i] = false;
        for (i = 0; i < kNumPlayerOptions; i++) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
            if (player.mType == kPlayerTypeHuman) {
                if (isTaken[player.mColor] == true) {
                    canStart = false;
                    gResource->GetString(kStringSameColor, text);
                    gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                } else
                    isTaken[player.mColor] = true;
            }
        }
        if (canStart == true) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];

            U32 team = player.mTeam;

            if (team != 0) {
                for (i = 1; i < kNumPlayerOptions; i++) {
                    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                    if (player.mType == kPlayerTypeComputer || player.mType == kPlayerTypeHuman) {
                        if (player.mTeam == 0 || team != player.mTeam)
                            goto teamsDiffer;
                    }
                }
                canStart = false;
                gResource->GetString(kStringOneTeam, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
            }
        }
    }
teamsDiffer:
    if (canStart == true) {
        if (EEWorld::DAT_00918300.GetGameOptions().mField_408 == true) {
            for (i = 0; i < kNumPlayerOptions; i++) {
                player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                if ((player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver) && !player.mIsReady) {
                    canStart = false;
                    gResource->GetString(kStringNotReady, text);
                    gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                    goto hide;
                }
            }
        }
        for (i = 1; i < kNumPlayerOptions; i++) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
            if ((player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver) && player.mField_30 > 0
                && canStart == true) {
                gResource->GetString(kStringFilesOnTheWay, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                canStart = false;
            }
        }
        return canStart;
    }
hide:
    if (EEWorld::DAT_00918300.GetGameOptions().mGameType != kGameTypeRandomMap) {
        for (i = 1; i < kNumPlayerOptions; i++)
            form->GetControl(kFileProgress + i)->SetDisplayMode(kDisplayHidden);
    }
    return canStart;
}

S32 EEUIELEIncChangeColor::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIControl *control = (UIControl *)entity;
    EEPlayerOptions player;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[control->GetIndex() - kColor];
    mColor++;
    if (mColor >= kNumPlayerOptions)
        mColor = 0;
    control->SetBgColor(EEColorTable::FUN_00526b85(mColor));
    player.mColor = mColor;
    NEMessage *message = new EEMPlayerInformation(kPlayerOptionColor, player.mPlayer, player.mColor, 0);

    DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
    ((EEUIELEDecChangeColor *)control->GetTriggerEvent(kTriggerRightButtonUp))->SetColor(mColor);
    EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 EEUIELEDecChangeColor::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIControl *control = (UIControl *)entity;
    EEPlayerOptions player;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[control->GetIndex() - kColor];
    if (mColor == 0)
        mColor = kNumPlayerOptions - 1;
    else
        mColor--;
    control->SetBgColor(EEColorTable::FUN_00526b85(mColor));
    player.mColor = mColor;
    NEMessage *message = new EEMPlayerInformation(kPlayerOptionColor, player.mPlayer, player.mColor, 0);

    DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
    ((EEUIELEIncChangeColor *)control->GetTriggerEvent(kTriggerButtonUp))->SetColor(mColor);
    EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 EEUIELEChangeTeam::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    EEPlayerOptions player;
    U32 index;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[list->GetIndex() - kTeam];
    if (list->GetCurrentSelection(index) == keseOK) {
        player.mTeam = index;
        NEMessage *message = new EEMPlayerInformation(kPlayerOptionTeam, player.mPlayer, player.mTeam, 0);

        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 EEUIELEChangePlayerType::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    UWideString text;
    EEPlayerOptions player;
    EEPlayerOptions host;
    bool isRemoved = false;
    bool isOther = false;
    U32 index;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[list->GetIndex() - kPlayerType];
    if (list->GetCurrentSelection(index) == keseOK) {
        if (DAT_0091984c->IsServer() == true && !player.mField_34) {
            isOther = player.mType != FUN_005c9268(index, DAT_009411c8[player.mPlayer]);
            if (isOther == true) {
                if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver) {
                    isRemoved = true;
#ifndef PORT
                    index--;                // docs/BUGS.md
#endif
                }
                player.mType = FUN_005c9268(index, DAT_009411c8[player.mPlayer]);
            }
        } else {
            switch (player.mType) {
            case kPlayerTypeHuman:
                isOther = index != 0;
                break;
            case kPlayerTypeObserver:
                isOther = index != 1;
                break;
            }
            if (isOther == true) {
                switch (index) {
                case 0:
                    player.mType = kPlayerTypeHuman;
                    break;
                case 1:
                    player.mType = kPlayerTypeObserver;
                    break;
                }
            }
        }
        if (isOther == true) {
            if (isRemoved == true) {
                EEPlayerOptions *removed = new EEPlayerOptions;

                *removed = player;
                gResource->GetString(kStringRemovePlayer, text);
                gUIManager->FUN_0065c6e5(text, 1, (UPTR)removed, FUN_005ca733, FUN_005ca702);
            }
            if (!isRemoved) {
                EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
                host = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];
                FUN_005cc14a(player, host, kPlayerOptionType);
                DAT_0091984c->ProcessGuaranteedLocalUserInput(
                    new EEMPlayerInformation(kPlayerOptionType, player.mPlayer, player.mType, 0), kNESlotAll);
            }
        }
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

// He isn't removed after all
static void FUN_005ca702(UPTR player)
{
    EEPlayerOptions *kept = (EEPlayerOptions *)player;

    ((UIComboBox *)gUIManager->GetFormByID(kFormGameSetup)->GetControl(kPlayerType + kept->mPlayer))
        ->SetCurrentSelection(0);
    delete (void *)kept;                    // docs/BUGS.md: its strings stay
}

static void FUN_005ca733(UPTR object)
{
    UWideString unused;
    UString unused2;
    EEServer *server = dynamic_cast<EEServer *>(DAT_0091984c);
    EEPlayerOptions player(*(EEPlayerOptions *)object);
    Class_004c2fc1 game;

    delete (void *)object;                  // docs/BUGS.md: its strings stay
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    player.mIsReady = false;
    player.mCivilization = DAT_00917bb0.GetField_10(kRowCitizenBonus);
    player.mName = "";
    player.mPing = 0;
    player.mTeam = 0;
    if (DAT_00919850 != NULL)
        DAT_00919850->FUN_004c9df8(game);
    if (player.mType != kPlayerTypeComputer)
        game.mHumanCount--;
    if (player.mType == kPlayerTypeClosed)
        game.mPlaceCount--;
    server->FUN_004c3407(player);
    if (DAT_00919850 != NULL)
        DAT_00919850->FUN_004cb163(game);
    EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
}

// The host is ready for the computer's players, too
S32 EEUIELEChangeReady::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;
    UWideString text;
    EEPlayerOptions player;
    EEPlayerOptions other;
    U32 i;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[box->GetIndex() - kReady];
    if (box->GetIsChecked() != player.mIsReady) {
        if (box->GetIsChecked() == true && !FUN_005cabb0(player.mColor)) {
            gResource->GetString(kStringColorTaken, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
            box->SetChecked(!box->GetIsChecked());
        } else if (DAT_0091984c->IsServer() == true) {
            for (i = 0; i < kNumPlayerOptions; i++) {
                player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                if (player.mField_34 || player.mType == kPlayerTypeComputer) {
                    player.mIsReady = box->GetIsChecked();
                    EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
                    NEMessage *message = new EEMPlayerInformation(kPlayerOptionIsReady, player.mPlayer, player.mIsReady == true, 0);

                    DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
                }
            }
        } else {
            player.mIsReady = box->GetIsChecked();
            EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer] = player;
            NEMessage *message = new EEMPlayerInformation(kPlayerOptionIsReady, player.mPlayer, player.mIsReady == true, 0);

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        }
        if (DAT_0091984c->IsServer() == true) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];
            player.mIsReady = box->GetIsChecked();
            for (i = 1; i < kNumPlayerOptions; i++) {
                other = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                if (other.mType == kPlayerTypeComputer)
                    other.mIsReady = player.mIsReady;
                FUN_005cc14a(other, player, kAllPlayerOptions);
            }
            FUN_005cc14a(player, player, kAllPlayerOptions);
            FUN_005cd0f3(EEWorld::DAT_00918300.GetGameOptions(), player);
        } else {
            other = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];
            FUN_005cc14a(player, other, kAllPlayerOptions);
        }
        if (box->GetIsChecked() == true)
            form->GetControl(kCancel)->SetDisplayMode(kDisplayHidden);
        else
            form->GetControl(kCancel)->SetDisplayMode(kDisplayShown);
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

// Whether there aren't several humans with this color. In a scenario they have those it gave them
static bool FUN_005cabb0(U32 color)
{
    EEPlayerOptions player;
    U32 count = 0;

    if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap) {
        for (U32 i = 0; i < kNumPlayerOptions; i++) {
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
            if (player.mColor == color && player.mType == kPlayerTypeHuman)
                count++;
        }
    }
    return count > 1 ? false : true;
}

S32 EEUIELEChangeVictory::ProcessEvent(UIForm *, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    if (box->GetIsChecked() != EEWorld::DAT_00918300.GetGameOptions().mVictoryAllowed) {
        NEMessage *message = new EEMGameOptions(kGameOptionVictoryAllowed, box->GetIsChecked() == true, UWideString(""));

        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        EEWorld::DAT_00918300.GetGameOptions().mVictoryAllowed = box->GetIsChecked() == true;
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

// --- the form shows what is set --------------------------------------------------------

void FUN_005cacb8()
{
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);

    if (gUIManager->IsFormVisible(form)) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->ReadLock();
        FUN_005ce2c4();

        U32 epoch = EEWorld::DAT_00918300.GetGameOptions().mEndingEpoch;

        if (EEWorld::DAT_00918300.GetGameOptions().mStartingEpoch != kNoEpoch)
            epoch -= EEWorld::DAT_00918300.GetGameOptions().mStartingEpoch;
        ((UIComboBox *)form->GetControl(kEpochEnd))->SetCurrentSelection(epoch);
        for (U32 i = 0; i < kNumPlayerOptions; i++) {
            if (EEWorld::DAT_00918300.GetGameOptions().mPlayers[i].mField_34 == true)
                FUN_005cad73(form, i);
        }
        if (DAT_0091984c->IsServer() == true) {
            FUN_005cb0a4(form);
            FUN_005cafbd(form);
        }
        form->GetEntityGroup(kGroupSettings)->Enable();
        EEWorld::DAT_00918300.GetGameOptions().mLock->ReadUnlock();
    }
}

// A player's own controls get their events
static void FUN_005cad73(UIForm *form, U32 player)
{
    UIEvent *type = new EEUIELEChangePlayerType;

    form->GetControl(kPlayerType + player)->SetTriggerEvent(kTriggerSelectionChanged, type);
    type->Dereference();

    UIEvent *next = new EEUIELEIncChangeColor(DAT_008a55f0[player]);

    form->GetControl(kColor + player)->SetTriggerEvent(kTriggerButtonUp, next);
    next->Dereference();

    UIEvent *previous = new EEUIELEDecChangeColor(DAT_008a55f0[player]);

    form->GetControl(kColor + player)->SetTriggerEvent(kTriggerRightButtonUp, previous);
    previous->Dereference();

    UIEvent *team = new EEUIELEChangeTeam;

    form->GetControl(kTeam + player)->SetTriggerEvent(kTriggerSelectionChanged, team);
    team->Dereference();

    UIEvent *ready = new EEUIELEChangeReady;

    form->GetControl(kReady + player)->SetTriggerEvent(kTriggerButtonUp, ready);
    ready->Dereference();
}

// What the host has of the others'
static void FUN_005cafbd(UIForm *form)
{
    UIEvent *type = new EEUIELEChangePlayerType;
    U32 i;

    for (i = 1; i < kNumPlayerOptions; i++)
        form->GetControl(kPlayerType + i)->SetTriggerEvent(kTriggerSelectionChanged, type);
    type->Dereference();

    UIEvent *citizenBonus = new EEUIELEChangeCitizenBonus;

    for (i = 0; i < kNumPlayerOptions; i++)
        form->GetControl(kCitizenBonus + i)->SetTriggerEvent(kTriggerSelectionChanged, citizenBonus);
    citizenBonus->Dereference();
}

// And the game's
static void FUN_005cb0a4(UIForm *form)
{
    UIEvent *event;

    event = new EEUIELEGameType;
    form->GetControl(kGameType)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameMapSize;
    form->GetControl(kMapSize)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameMapType;
    form->GetControl(kMapType)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameResources;
    form->GetControl(kResources)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameEpochStart;
    form->GetControl(kEpochStart)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEEpochEnd;
    form->GetControl(kEpochEnd)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameUnitLimit;
    form->GetControl(kUnitLimit)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameWondersForVictory;
    form->GetControl(kWonders)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameVariant;
    form->GetControl(kVariant)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameDifficulty;
    form->GetControl(kDifficulty)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameSpeed;
    form->GetControl(kSpeed)->SetTriggerEvent(kTriggerSelectionChanged, event);
    event->Dereference();
    event = new EEUIELEGameRecordGames;
    form->GetControl(kRecordGame)->SetTriggerEvent(kTriggerChecked, event);
    form->GetControl(kRecordGame)->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
    event = new EEUIELEGameRevealMap;
    form->GetControl(kRevealMap)->SetTriggerEvent(kTriggerChecked, event);
    form->GetControl(kRevealMap)->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
    event = new EEUIELEGameTeamIslands;
    form->GetControl(kCustomCivs)->SetTriggerEvent(kTriggerChecked, event);
    form->GetControl(kCustomCivs)->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
    event = new EEUIELEGameLockTeams;
    form->GetControl(kLockTeams)->SetTriggerEvent(kTriggerChecked, event);
    form->GetControl(kLockTeams)->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
    event = new EEUIELEGameLockSpeed;
    form->GetControl(kLockSpeed)->SetTriggerEvent(kTriggerChecked, event);
    form->GetControl(kLockSpeed)->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
    event = new EEUIELEGameCheatCodes;
    form->GetControl(kCheatCodes)->SetTriggerEvent(kTriggerChecked, event);
    form->GetControl(kCheatCodes)->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
#ifdef PORT
    for (U32 i = 0; i < kRuleCount; i++) {
        event = new EEUIELEGameRule(kRuleBoxes[i].mRule);
        form->GetControl(sRuleBoxes[i][0])->SetTriggerEvent(kTriggerChecked, event);
        form->GetControl(sRuleBoxes[i][0])->SetTriggerEvent(kTriggerUnchecked, event);
        event->Dereference();
    }
#endif
    event = new EEUIELEChangeVictory;
    form->GetControl(kVictory)->SetTriggerEvent(kTriggerChecked, event);
    form->GetControl(kVictory)->SetTriggerEvent(kTriggerUnchecked, event);
    event->Dereference();
}

// The saved game or scenario that is selected becomes the next game's, if those who are there fit it
static S32 FUN_005cb5df(const UString &directory, const UString &extension, UString &name, U32 gameType)
{
    EEPSaveGameHeader header;
    EEPlayerOptions player;
    EEGameOptions saved;
    EEGameOptions next;
    std::vector<UWideString> problems;
    UWideString text;
    UWideString unused;
    UString baseName;
    UString fileName;
    FSFileSpec *file = NULL;
    UIFileListBox *list = (UIFileListBox *)gUIManager->GetFormByID(kFormLoad)->GetControl(kFileList);
    bool isChosen = false;
    U32 index;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();

    S32 error = list->GetCurrentSelection(index);

    if (error == keseOK) {
        baseName = list->GetData(index);
        fileName = baseName + extension;
        error = FUN_005408fc(fileName, directory, file);
        if (error == keseOK) {
            header.mMajor = EEPSaveGameHeader::DAT_0082c90c;
            header.mMinor = EEPSaveGameHeader::DAT_0082c910;
            error = header.FUN_0053f60a(file);
            if (error == keseOK) {
                U32 fileID = header.mFileID;

                name = baseName;
                saved = header.mOptions;
                next = EEWorld::DAT_00918300.GetGameOptions();
                next.mGameType = gameType;
                if (FUN_00541004(saved, next, false, problems, header.mPlayerCount - 1) == true) {
                    for (U32 i = 1; i < kNumPlayerOptions; i++) {
                        player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                        if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver) {
                            ((EEServer *)DAT_0091984c)->AbortXfer(player.mField_30);
                            player.mField_30 = 0;
                            ((EEServer *)DAT_0091984c)->XferFileToClient(
                                *file, fileID, ((EEServer *)DAT_0091984c)->FUN_004c37c4(i), player.mField_30, false);
                            EEWorld::DAT_00918300.GetGameOptions().mPlayers[i] = player;
                        }
                    }
                    EEWorld::DAT_00918300.GetGameOptions().mGameType = gameType;
                    EEWorld::DAT_00918300.GetGameOptions().mMapType = UWideString(fileName);
                    error = FUN_005cc073(&header);
                    if (error == keseOK)
                        error = FUN_005cb9af(&header);
                    isChosen = true;
                } else {
                    text = "";
                    for (U32 i = 0; i < problems.size(); i++)
                        text += problems[i] + "\n";
                    gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
                    error = kErrorFailed;
                }
            } else {
                gResource->GetString(kStringBadFile, text);
                gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
            }
        } else {
            gResource->GetString(kStringNoFile, text);
            gUIManager->FUN_0065c6a9(text, 1, 0, NULL, true);
        }
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    if (isChosen == true) {
        gUIManager->GetFormByID(kFormLoad)->SetFormOpenEvent(NULL);
        gUIManager->GetFormByID(kFormLoad)->GetManager()->Pop();
        FUN_005ce239();
    }
    SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
    return error;
}

// The players that are there get those of the saved game with their names, or in a scenario any for a human, and the
// places that are left the others. 9 if someone is left over
static S32 FUN_005cb9af(EEPSaveGameHeader *header)
{
    std::vector<EEPlayerOptions> places;
    std::vector<EEPlayerOptions> humans;
    EEPlayerOptions host;
    EEPlayerOptions saved;
    EEPlayerOptions player;
    S32 error;
    S32 i;
    U32 j;

    for (i = kNumPlayerOptions - 1; i >= 0; i--) {
        player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
        if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
            humans.push_back(player);
        else {
            player.mType = kPlayerTypeClosed;
            places.push_back(player);
        }
    }
    error = humans.size() > 0 ? keseOK : kErrorFailed;
    if (error == keseOK) {
        if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame) {
            for (i = 0; i < kNumPlayerOptions; i++) {
                saved = header->mOptions.mPlayers[i];
                if (saved.mType == kPlayerTypeHuman || saved.mType == kPlayerTypeObserver) {
                    for (j = 0; j < humans.size(); j++) {
                        if (humans[j].mName == saved.mName) {
                            humans[j].mType = saved.mType;
                            humans[j].mField_4 = saved.mField_4;
                            humans[j].mCivilization = saved.mCivilization;
                            humans[j].mColor = saved.mColor;
                            humans[j].mTeam = saved.mTeam;
                            humans[j].mField_36 = saved.mField_36;
                            EEWorld::DAT_00918300.GetGameOptions().mPlayers[humans[j].mPlayer] = humans[j];
                            humans.erase(humans.begin() + j);
                            goto next;
                        }
                    }
                }

                U32 type;

                if (saved.mType == kPlayerTypeHuman || saved.mType == kPlayerTypeObserver)
                    type = kPlayerTypeOpen;
                else
                    type = saved.mType == kPlayerTypeComputer ? kPlayerTypeComputer : kPlayerTypeClosed;
                places.back().mType = type;
                places.back().mName = saved.mName;
                places.back().mCivilization = saved.mCivilization;
                places.back().mField_4 = saved.mType;
                places.back().mColor = saved.mColor;
                places.back().mTeam = saved.mTeam;
                places.back().mField_36 = saved.mField_36;
                EEWorld::DAT_00918300.GetGameOptions().SetPlayer(places.back().mPlayer, places.back());
                places.pop_back();
            next:;
            }
        } else {
            saved = header->mOptions.mPlayers[0];
            humans.back().mCivilization = saved.mCivilization;
            humans.back().mColor = saved.mColor;
            humans.back().mTeam = saved.mTeam;
            humans.back().mField_36 = saved.mField_36;
            EEWorld::DAT_00918300.GetGameOptions().SetPlayer(humans.back().mPlayer, humans.back());
            humans.pop_back();
            for (i = 1; i < (S32)kNumPlayerOptions; i++) {
                if (i < header->mPlayerCount - 1) {
                    saved = header->mOptions.mPlayers[i];
                    if (saved.mField_36 == true) {
                        places.back().mType = kPlayerTypeComputer;
                        places.back().mName = saved.mName;
                        places.back().mCivilization = saved.mCivilization;
                        places.back().mField_4 = saved.mType;
                        places.back().mColor = saved.mColor;
                        places.back().mTeam = saved.mTeam;
                        places.back().mField_36 = saved.mField_36;
                        EEWorld::DAT_00918300.GetGameOptions().SetPlayer(places.back().mPlayer, places.back());
                        places.pop_back();
                    } else if (humans.size() > 0) {
                        humans.back().mCivilization = saved.mCivilization;
                        humans.back().mColor = saved.mColor;
                        humans.back().mTeam = saved.mTeam;
                        humans.back().mField_36 = saved.mField_36;
                        EEWorld::DAT_00918300.GetGameOptions().SetPlayer(humans.back().mPlayer, humans.back());
                        humans.pop_back();
                    } else {
                        places.back().mType = kPlayerTypeOpen;
                        places.back().mName = saved.mName;
                        places.back().mCivilization = saved.mCivilization;
                        places.back().mField_4 = saved.mType;
                        places.back().mColor = saved.mColor;
                        places.back().mTeam = saved.mTeam;
                        places.back().mField_36 = saved.mField_36;
                        EEWorld::DAT_00918300.GetGameOptions().SetPlayer(places.back().mPlayer, places.back());
                        places.pop_back();
                    }
                } else {
                    places.back().mType = kPlayerTypeClosed;
                    places.back().mField_4 = kPlayerTypeClosed;
                    places.back().mField_36 = false;
                    EEWorld::DAT_00918300.GetGameOptions().SetPlayer(places.back().mPlayer, places.back());
                    places.pop_back();
                }
            }
        }
    }
#ifdef PORT
    if (error == keseOK)
#endif
    error = humans.size() == 0 ? keseOK : kErrorFailed;         // docs/BUGS.md
    if (error == keseOK) {
        for (i = 0; i < kNumPlayerOptions; i++) {
            DAT_0091984c->ProcessGuaranteedLocalUserInput(
                new EEMFullPlayerInformation(EEWorld::DAT_00918300.GetGameOptions().mPlayers[i]), kNESlotAll);
            player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
            host = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];
            FUN_005cc14a(player, host, kAllPlayerOptions);
        }
    }
    return error;
}

// The game's settings become those of the saved game or scenario
static S32 FUN_005cc073(EEPSaveGameHeader *header)
{
    EEGameOptions saved(header->mOptions);

    EEWorld::DAT_00918300.GetGameOptions().mMapSize = saved.mMapSize;
    EEWorld::DAT_00918300.GetGameOptions().mStartingResources = saved.mStartingResources;
    EEWorld::DAT_00918300.GetGameOptions().mStartingEpoch = saved.mStartingEpoch;
    EEWorld::DAT_00918300.GetGameOptions().mEndingEpoch = saved.mEndingEpoch;
    EEWorld::DAT_00918300.GetGameOptions().mGameUnitLimit = saved.mGameUnitLimit;
    EEWorld::DAT_00918300.GetGameOptions().mWondersForVictory = saved.mWondersForVictory;
    EEWorld::DAT_00918300.GetGameOptions().mGameVariant = saved.mGameVariant;
    EEWorld::DAT_00918300.GetGameOptions().mDifficultyLevel = saved.mDifficultyLevel;
    EEWorld::DAT_00918300.GetGameOptions().mGameSpeed = saved.mGameSpeed;
    EEWorld::DAT_00918300.GetGameOptions().mRecordGame = saved.mRecordGame;
    EEWorld::DAT_00918300.GetGameOptions().mAllowCustomCivs = saved.mAllowCustomCivs;
    EEWorld::DAT_00918300.GetGameOptions().mRevealMap = saved.mRevealMap;
    EEWorld::DAT_00918300.GetGameOptions().mLockTeams = saved.mLockTeams;
    EEWorld::DAT_00918300.GetGameOptions().mLockSpeed = saved.mLockSpeed;
    EEWorld::DAT_00918300.GetGameOptions().mCheatCodes = saved.mCheatCodes;
    EEWorld::DAT_00918300.GetGameOptions().mVictoryAllowed = saved.mVictoryAllowed;
    DAT_0091984c->ProcessGuaranteedLocalUserInput(new EEMFullGameOptions(EEWorld::DAT_00918300.GetGameOptions()), kNESlotAll);
    return 0;
}

// Shows a player's settings, or one of them. host is the first player
static void FUN_005cc14a(EEPlayerOptions &player, EEPlayerOptions &host, U32 option)
{
    UWideString text;
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);

    if (form->GetManager()->IsFormVisible(form) == true) {
        if (player.mField_34 == true && EEWorld::DAT_00918300.GetGameOptions().mField_408 == true)
            ((EEUIELEChat *)form->GetControl(kChatLine)->GetTriggerEvent(kTriggerEnter))->SetName(player.mName);
        if (option == kPlayerOptionType || option == kAllPlayerOptions) {
            if (DAT_0091984c->IsServer() == true)
                FUN_005ccee2(player, host);
            else
                FUN_005cc757(player, host);
            FUN_005ccca7(player, host);
        }
        if (option == kPlayerOptionIsReady || option == kAllPlayerOptions) {
            if (player.mField_34 == true) {
                if (EEWorld::DAT_00918300.GetGameOptions().mField_408 == true) {
                    form->GetControl(kReady + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
                    form->GetControl(kReadyMark + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                } else {
                    form->GetControl(kReady + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                    form->GetControl(kReadyMark + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                }
            } else if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver) {
                form->GetControl(kReady + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kReadyMark + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
            } else {
                form->GetControl(kReady + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kReadyMark + player.mPlayer)->SetDisplayMode(kDisplayHidden);
            }
            ((UICheckBox *)form->GetControl(kReady + player.mPlayer))->SetChecked(player.mIsReady);
            ((UIBitmap *)form->GetControl(kReadyMark + player.mPlayer))
                ->SetBitmap(player.mIsReady == true ? gUIManager->GetCheckDownOn() : gUIManager->GetCheckDownOff());
        }
        if (option == kPlayerOptionColor || option == kAllPlayerOptions) {
            if (player.mType == kPlayerTypeHuman) {
                if (player.mField_34 == true && !player.mIsReady
                    && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap) {
                    form->GetControl(kColor + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
                    form->GetControl(kColorText + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                } else {
                    form->GetControl(kColor + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                    form->GetControl(kColorText + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
                }
            } else {
                form->GetControl(kColor + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kColorText + player.mPlayer)->SetDisplayMode(kDisplayHidden);
            }
            form->GetControl(kColor + player.mPlayer)->SetBgOpacity(1.0f);
            form->GetControl(kColor + player.mPlayer)->SetBgColor(EEColorTable::FUN_00526b85(player.mColor));
            if (form->GetControl(kColor + player.mPlayer)->GetTriggerEvent(kTriggerRightButtonUp) != NULL) {
                ((EEUIELEDecChangeColor *)form->GetControl(kColor + player.mPlayer)->GetTriggerEvent(kTriggerRightButtonUp))
                    ->SetColor(player.mColor);
                ((EEUIELEIncChangeColor *)form->GetControl(kColor + player.mPlayer)->GetTriggerEvent(kTriggerButtonUp))
                    ->SetColor(player.mColor);
            }
            form->GetControl(kColorText + player.mPlayer)->SetBgOpacity(1.0f);
            form->GetControl(kColorText + player.mPlayer)->SetBgColor(EEColorTable::FUN_00526b85(player.mColor));
        }
        if (option == kPlayerOptionTeam || option == kAllPlayerOptions) {
            if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeComputer
                || (player.mType == kPlayerTypeOpen && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeScenario
                    && host.mIsReady == true)) {
                if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap && !player.mIsReady
                    && (player.mField_34 == true || (DAT_0091984c->IsServer() && player.mType == kPlayerTypeComputer))) {
                    form->GetControl(kTeam + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
                    form->GetControl(kTeamText + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                } else {
                    form->GetControl(kTeam + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                    form->GetControl(kTeamText + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
                }
            } else {
                form->GetControl(kTeam + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kTeamText + player.mPlayer)->SetDisplayMode(kDisplayHidden);
            }
            if (player.mTeam == 0)
                text = "-";
            else
                sprintf(text, "%d", player.mTeam);

            U32 index;

            if (((UIComboBox *)form->GetControl(kTeam + player.mPlayer))->GetCurrentSelection(index) != keseOK
                || index != EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer].mTeam)
                ((UIComboBox *)form->GetControl(kTeam + player.mPlayer))
                    ->SetCurrentSelection(EEWorld::DAT_00918300.GetGameOptions().mPlayers[player.mPlayer].mTeam);
            ((UITextLabel *)form->GetControl(kTeamText + player.mPlayer))->SetText(text);
        }
        if (option == kPlayerOptionCivilization || option == kAllPlayerOptions) {
            if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeComputer
                || (player.mType == kPlayerTypeOpen && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeScenario
                    && host.mIsReady == true)) {
                if (DAT_0091984c->IsServer() == true && !host.mIsReady
                    && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap) {
                    form->GetControl(kCitizenBonus + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
                    form->GetControl(kCitizenBonusText + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                } else {
                    form->GetControl(kCitizenBonus + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                    form->GetControl(kCitizenBonusText + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
                }
            } else {
                form->GetControl(kCitizenBonus + player.mPlayer)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kCitizenBonusText + player.mPlayer)->SetDisplayMode(kDisplayHidden);
            }
            ((UIComboBox *)form->GetControl(kCitizenBonus + player.mPlayer))->SetCurrentSelection(player.mCivilization - 1);
            sprintf(text, "%d", player.mCivilization);
            ((UITextLabel *)form->GetControl(kCitizenBonusText + player.mPlayer))->SetText(text);
        }
        if (option == kPlayerOptionPing || option == kAllPlayerOptions) {
            if ((player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver) && player.mPlayer != 0)
                form->GetControl(kPing + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
            else
                form->GetControl(kPing + player.mPlayer)->SetDisplayMode(kDisplayHidden);
            ((EEUICPing *)form->GetControl(kPing + player.mPlayer))->FUN_00641f37(player.mPing);
        }
    }
}

// A player's name and type, for one who isn't the host
static void FUN_005cc757(EEPlayerOptions &player, EEPlayerOptions &host)
{
    UWideString text;
    U32 types = kTypesOfPlace;
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);

    if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap && player.mField_34 == true)
        types = kTypesOfOwn;
    if (DAT_009411c8[player.mPlayer] != types) {
        FUN_005cc8a5(types, player, (UIComboBox *)form->GetControl(kPlayerType + player.mPlayer));
        DAT_009411c8[player.mPlayer] = types;
    }
    if (player.mType == kPlayerTypeComputer
        || (player.mType == kPlayerTypeOpen && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeScenario
            && host.mIsReady == true)) {
        gResource->GetString(kStringComputer, text);
        ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->SetText(text);
    } else if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver
               || (player.mType == kPlayerTypeOpen && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame))
        ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->SetText(player.mName);
    else if (player.mType == kPlayerTypeOpen) {
        gResource->GetString(kStringOpen, text);
        ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->SetText(text);
    } else {
        gResource->GetString(kStringClosed, text);
        ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->SetText(text);
    }
    if (player.mType == kPlayerTypeComputer)
        FUN_005ccabc(player.mPlayer, kNotShown, kAsText, kNotShown, kAsText);
    else if (player.mType == kPlayerTypeHuman) {
        if (player.mField_34 == true) {
            if (EEWorld::DAT_00918300.GetGameOptions().mField_408)
                FUN_005ccabc(player.mPlayer, kAsControl, kAsControl, kAsControl, kAsText);
            else
                FUN_005ccabc(player.mPlayer, kAsControl, kAsControl, kAsControl, kAsControl);
        } else
            FUN_005ccabc(player.mPlayer, kAsText, kAsText, kAsText, kAsText);
    } else if (player.mType == kPlayerTypeObserver) {
        if (player.mField_34 == true)
            FUN_005ccabc(player.mPlayer, kAsControl, kNotShown, kNotShown, kNotShown);
        else
            FUN_005ccabc(player.mPlayer, kAsText, kNotShown, kNotShown, kNotShown);
    } else
        FUN_005ccabc(player.mPlayer, kNotShown, kNotShown, kNotShown, kNotShown);
}

// Fills the list of a player's types
static void FUN_005cc8a5(U32 types, EEPlayerOptions &player, UIComboBox *list)
{
    UWideString text;

    list->DeleteAllEntries();
    switch (types) {
    case kTypesOfScenarioOther:
        list->AppendLine(player.mName);
        gResource->GetString(kStringOpen, text);
        list->AppendLine(text);
        gResource->GetString(kStringComputer, text);
        list->AppendLine(text);
        break;
    case kTypesOfScenarioPlace:
        gResource->GetString(kStringOpen, text);
        list->AppendLine(text);
        gResource->GetString(kStringComputer, text);
        list->AppendLine(text);
        break;
    case kTypesOfOwn:
        list->AppendLine(player.mName);
        gResource->GetString(kStringObserver, text);
        list->AppendLine(text);
        break;
    case kTypesOfOther:
        list->AppendLine(player.mName);
        // and what a place without a player has
    case kTypesOfPlace:
        gResource->GetString(kStringOpen, text);
        list->AppendLine(text);
        gResource->GetString(kStringComputer, text);
        list->AppendLine(text);
        gResource->GetString(kStringClosed, text);
        list->AppendLine(text);
        break;
    }
    FUN_005cca06(types, player, list);
}

// And selects his, without an event
static void FUN_005cca06(U32 types, EEPlayerOptions &player, UIComboBox *list)
{
    UIEvent *event = list->GetTriggerEvent(kTriggerSelectionChanged);

    if (event != NULL) {
        event->Reference();
        list->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    }
    switch (types) {
    case kTypesOfPlace:
        if (player.mType == kPlayerTypeOpen)
            list->SetCurrentSelection(0);
        else if (player.mType == kPlayerTypeComputer)
            list->SetCurrentSelection(1);
        else
            list->SetCurrentSelection(2);
        break;
    case kTypesOfOther:
        if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
            list->SetCurrentSelection(0);
        else if (player.mType == kPlayerTypeOpen)
            list->SetCurrentSelection(1);
        else if (player.mType == kPlayerTypeComputer)
            list->SetCurrentSelection(2);
        else
            list->SetCurrentSelection(3);
        break;
    case kTypesOfOwn:
        if (player.mType == kPlayerTypeHuman)
            list->SetCurrentSelection(0);
        else
            list->SetCurrentSelection(1);
        break;
    case kTypesOfScenarioPlace:
        if (player.mType == kPlayerTypeOpen)
            list->SetCurrentSelection(0);
        else
            list->SetCurrentSelection(1);
        break;
    case kTypesOfScenarioOther:
        if (player.mType == kPlayerTypeOpen)
            list->SetCurrentSelection(1);
        else if (player.mType == kPlayerTypeComputer)
            list->SetCurrentSelection(2);
        else
            list->SetCurrentSelection(0);
        break;
    }
    if (event != NULL) {
        list->SetTriggerEvent(kTriggerSelectionChanged, event);
        event->Dereference();
    }
}

// Which of a player's settings are shown, and how
static void FUN_005ccabc(U32 player, U32 ready, U32 team, U32 color, U32 citizenBonus)
{
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);

    if (ready < kNotShown) {
        form->GetControl(kReadyMark + player)->SetDisplayMode(ready == kAsText);
        form->GetControl(kReady + player)->SetDisplayMode(ready == kAsControl);
    } else {
        form->GetControl(kReadyMark + player)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kReady + player)->SetDisplayMode(kDisplayHidden);
    }
    if (team < kNotShown) {
        form->GetControl(kTeamText + player)->SetDisplayMode(team == kAsText);
        form->GetControl(kTeam + player)->SetDisplayMode(team == kAsControl);
        if (team == kAsControl) {
            UIEvent *event = new EEUIELEChangeTeam;

            form->GetControl(kTeam + player)->SetTriggerEvent(kTriggerSelectionChanged, event);
            event->Dereference();
        } else
            form->GetControl(kTeam + player)->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    } else {
        form->GetControl(kTeamText + player)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kTeam + player)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kTeam + player)->SetTriggerEvent(kTriggerSelectionChanged, NULL);
    }
    if (color < kNotShown) {
        form->GetControl(kColorText + player)->SetDisplayMode(color == kAsText);
        form->GetControl(kColor + player)->SetDisplayMode(color == kAsControl);
    } else {
        form->GetControl(kColorText + player)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kColor + player)->SetDisplayMode(kDisplayHidden);
    }
    if (citizenBonus < kNotShown) {
        form->GetControl(kCitizenBonusText + player)->SetDisplayMode(citizenBonus == kAsText);
        form->GetControl(kCitizenBonus + player)->SetDisplayMode(citizenBonus == kAsControl);
    } else {
        form->GetControl(kCitizenBonusText + player)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kCitizenBonus + player)->SetDisplayMode(kDisplayHidden);
    }
}

// Whether a player's type can be changed, and the color of his name
static void FUN_005ccca7(EEPlayerOptions &player, EEPlayerOptions &host)
{
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);

    if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame
        || (DAT_0091984c->IsServer() != true && player.mField_34 != true)) {
        form->GetControl(kPlayerType + player.mPlayer)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kPlayerName + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
    } else if (((!player.mIsReady && player.mField_34 == true && EEWorld::DAT_00918300.GetGameOptions().mField_408 == true)
                || (DAT_0091984c->IsServer() == true && !host.mIsReady && player.mField_34 == false))
               && (EEWorld::DAT_00918300.GetGameOptions().mGameType != kGameTypeScenario
                   || (!player.mField_36 && player.mField_34 == false && player.mType != kPlayerTypeClosed))) {
        form->GetControl(kPlayerType + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
        form->GetControl(kPlayerName + player.mPlayer)->SetDisplayMode(kDisplayHidden);
    } else {
        form->GetControl(kPlayerType + player.mPlayer)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kPlayerName + player.mPlayer)->SetDisplayMode(player.mPlayer < kNumPlayersShown);
    }
    if (player.mType == kPlayerTypeOpen && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame) {
        if (player.mField_4 == kPlayerTypeHuman)
            ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->GetGEText()->SetFgColor(GEColor(1.0f, 0.0f, 0.0f));
        else
            ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->GetGEText()->SetFgColor(GEColor(1.0f, 1.0f, 0.0f));
    } else {
        if (player.mType != kPlayerTypeObserver) {
            ((UIComboBox *)form->GetControl(kPlayerType + player.mPlayer))->GetTextLabel()->GetGEText()
                ->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
            ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->GetGEText()->SetFgColor(GEColor(1.0f, 1.0f, 1.0f));
        } else {
            ((UIComboBox *)form->GetControl(kPlayerType + player.mPlayer))->GetTextLabel()->GetGEText()
                ->SetFgColor(GEColor(0.0f, 1.0f, 0.0f));
            ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->GetGEText()->SetFgColor(GEColor(0.0f, 1.0f, 0.0f));
        }
        form->GetControl(kPlayerType + player.mPlayer)->SetDirty(true);
    }
    form->GetControl(kPlayerName + player.mPlayer)->SetDirty(true);
}

// A player's name and type, for the host
static void FUN_005ccee2(EEPlayerOptions &player, EEPlayerOptions &host)
{
    UWideString text;
    U32 types = kTypesOfPlace;
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);

    if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap) {
        if (player.mField_34 == true)
            types = kTypesOfOwn;
        else if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
            types = kTypesOfOther;
    } else if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeScenario && !player.mField_36) {
        if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver)
            types = kTypesOfScenarioOther;
        else
            types = kTypesOfScenarioPlace;
    }
    if (DAT_009411c8[player.mPlayer] != types) {
        FUN_005cc8a5(types, player, (UIComboBox *)form->GetControl(kPlayerType + player.mPlayer));
        DAT_009411c8[player.mPlayer] = types;
    }
    if (player.mType == kPlayerTypeComputer
        || (player.mType == kPlayerTypeOpen && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeScenario
            && host.mIsReady == true)) {
        gResource->GetString(kStringComputer, text);
        ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->SetText(text);
    } else if (player.mType == kPlayerTypeHuman || player.mType == kPlayerTypeObserver
               || (player.mType == kPlayerTypeOpen && EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeSavedGame))
        ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->SetText(player.mName);
    else if (player.mType == kPlayerTypeOpen) {
        gResource->GetString(kStringOpen, text);
        ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->SetText(text);
    } else {
        gResource->GetString(kStringClosed, text);
        ((UITextLabel *)form->GetControl(kPlayerName + player.mPlayer))->SetText(text);
    }
    if (player.mType == kPlayerTypeComputer) {
        if (EEWorld::DAT_00918300.GetGameOptions().mGameType != kGameTypeScenario)
            FUN_005ccabc(player.mPlayer, kNotShown, kAsControl, kNotShown, kAsControl);
        else
            FUN_005ccabc(player.mPlayer, kNotShown, kAsText, kNotShown, kAsText);
    } else if (player.mType == kPlayerTypeHuman) {
        if (EEWorld::DAT_00918300.GetGameOptions().mGameType != kGameTypeScenario) {
            if (player.mField_34 == true)
                FUN_005ccabc(player.mPlayer, kAsControl, kAsControl, kAsControl, kAsControl);
            else
                FUN_005ccabc(player.mPlayer, kAsText, kAsText, kAsText, kAsText);
        } else
            FUN_005ccabc(player.mPlayer, kNotShown, kAsText, kNotShown, kAsText);
    } else if (player.mType == kPlayerTypeObserver) {
        if (EEWorld::DAT_00918300.GetGameOptions().mGameType != kGameTypeScenario) {
            if (player.mField_34 == true)
                FUN_005ccabc(player.mPlayer, kAsControl, kNotShown, kNotShown, kNotShown);
            else
                FUN_005ccabc(player.mPlayer, kAsText, kNotShown, kNotShown, kNotShown);
        } else
            FUN_005ccabc(player.mPlayer, kNotShown, kAsText, kNotShown, kAsText);
    } else
        FUN_005ccabc(player.mPlayer, kNotShown, kNotShown, kNotShown, kNotShown);
}

// What another thread has changed: the form shows it again
void FUN_005cd07d(U32 index, U32 option)
{
    EEPlayerOptions player;
    EEPlayerOptions host;

    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadLock();
    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[index];
    host = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];
    FUN_005cc14a(player, host, option);
    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadUnlock();
}

// Shows the game's settings, if the form isn't covered. Those who can't change them see texts
static void FUN_005cd0f3(const EEGameOptions &options, const EEPlayerOptions &host)
{
    UWideString text;
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);
    bool isReady = host.mIsReady;
    bool isServer = DAT_0091984c->IsServer();
    U32 index;
    U32 line;

    if (form == gUIManager->GetCurrentForm()) {
        switch (options.mGameType) {
        case kGameTypeRandomMap:
            line = 0;
            break;
        case kGameTypeScenario:
            line = 2;
            break;
        case kGameTypeSavedGame:
            line = 1;
            break;
        default:
            line = 0;
            break;
        }
        if (isServer
            && (((UIComboBox *)form->GetControl(kGameType))->GetCurrentSelection(index) != keseOK || index != line))
            ((UIComboBox *)form->GetControl(kGameType))->SetCurrentSelection(line);
        switch (options.mGameType) {
        case kGameTypeRandomMap:
            gResource->GetString(DAT_008afd6c[0], text);
            break;
        case kGameTypeScenario:
            gResource->GetString(DAT_008afd6c[2], text);
            break;
        case kGameTypeSavedGame:
            gResource->GetString(DAT_008afd6c[1], text);
            break;
        }
        ((UITextLabel *)form->GetControl(kGameTypeText))->SetText(text);
        if (isServer && !isReady && EEWorld::DAT_00918300.GetGameOptions().mField_408 == true) {
            form->GetControl(kGameType)->SetDisplayMode(kDisplayShown);
            form->GetControl(kGameTypeText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kGameType)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kGameTypeText)->SetDisplayMode(kDisplayShown);
        }

        ((UIComboBox *)form->GetControl(kMapSize))->SetCurrentSelection(options.mMapSize);
        ((UIComboBox *)form->GetControl(kMapSize))->GetCurrentSelection(index);
#ifdef PORT
        text = GetMapSizeName(index);
#else
        gResource->GetString(kStringMapSizes + index, text);
#endif
        ((UITextLabel *)form->GetControl(kMapSizeText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap) {
            form->GetControl(kMapSizeLabel)->SetDisplayMode(kDisplayShown);
            if (isServer && !isReady) {
                form->GetControl(kMapSize)->SetDisplayMode(kDisplayShown);
                form->GetControl(kMapSizeText)->SetDisplayMode(kDisplayHidden);
            } else {
                form->GetControl(kMapSize)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kMapSizeText)->SetDisplayMode(kDisplayShown);
            }
        } else {
            form->GetControl(kMapSizeLabel)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kMapSize)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kMapSizeText)->SetDisplayMode(kDisplayHidden);
        }

        if (FUN_0066d65e(options.mMapType, index) != keseOK)
            index = 0;
        if (EEWorld::DAT_00918300.GetGameOptions().mGameType == kGameTypeRandomMap)
            ((UIComboBox *)form->GetControl(kMapType))->SetCurrentSelection(index);
        text = FUN_0066d5e9(options.mMapType);
        ((UITextLabel *)form->GetControl(kMapTypeText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap) {
            form->GetControl(kMapTypeLabel)->SetDisplayMode(kDisplayShown);
            if (isServer && !isReady) {
                form->GetControl(kMapType)->SetDisplayMode(kDisplayShown);
                form->GetControl(kMapTypeText)->SetDisplayMode(kDisplayHidden);
            } else {
                form->GetControl(kMapType)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kMapTypeText)->SetDisplayMode(kDisplayShown);
            }
        } else {
            form->GetControl(kMapTypeLabel)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kMapType)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kMapTypeText)->SetDisplayMode(kDisplayHidden);
        }

        if (options.mGameType == kGameTypeRandomMap) {
            form->GetControl(kMapName)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kMapNameLabel)->SetDisplayMode(kDisplayHidden);
        } else {
            ((UITextLabel *)form->GetControl(kMapName))->SetText(EEWorld::DAT_00918300.GetGameOptions().mMapType);
            form->GetControl(kMapName)->SetDisplayMode(kDisplayShown);
            form->GetControl(kMapNameLabel)->SetDisplayMode(kDisplayShown);
        }

        ((UIComboBox *)form->GetControl(kResources))->SetCurrentSelection(options.mStartingResources);
        gResource->GetString(EEStartingResources::FUN_00526bc1(options.mStartingResources)->mNameString, text);
        ((UITextLabel *)form->GetControl(kResourcesText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kResources)->SetDisplayMode(kDisplayShown);
            form->GetControl(kResourcesText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kResources)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kResourcesText)->SetDisplayMode(kDisplayShown);
        }

        gResource->GetString(kStringEpochs + options.mStartingEpoch, text);
        ((UITextLabel *)form->GetControl(kEpochStartText))->SetText(text);
        if (((UIComboBox *)form->GetControl(kEpochStart))->GetCurrentSelection(index) != keseOK)
            ((UIComboBox *)form->GetControl(kEpochStart))->SetCurrentSelection(options.mStartingEpoch);
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kEpochStart)->SetDisplayMode(kDisplayShown);
            form->GetControl(kEpochStartText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kEpochStart)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kEpochStartText)->SetDisplayMode(kDisplayShown);
        }

        gResource->GetString(kStringEpochs + options.mEndingEpoch, text);
        ((UITextLabel *)form->GetControl(kEpochEndText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kEpochEnd)->SetDisplayMode(kDisplayShown);
            form->GetControl(kEpochEndText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kEpochEnd)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kEpochEndText)->SetDisplayMode(kDisplayShown);
        }

        U32 limit = options.mGameUnitLimit;
        U32 step = (limit - DAT_00917bb0.GetField_10(kRowUnitLimit)) / kUnitLimitStep;

        ((UIComboBox *)form->GetControl(kUnitLimit))->SetCurrentSelection(step);
        sprintf(text, "%d", options.mGameUnitLimit);
        ((UITextLabel *)form->GetControl(kUnitLimitText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kUnitLimit)->SetDisplayMode(kDisplayShown);
            form->GetControl(kUnitLimitText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kUnitLimit)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kUnitLimitText)->SetDisplayMode(kDisplayShown);
        }

        ((UIComboBox *)form->GetControl(kWonders))->SetCurrentSelection(options.mWondersForVictory);
        if (options.mWondersForVictory > 0)
            sprintf(text, "%d", options.mWondersForVictory);
        else
            gResource->GetString(kStringNoWonders, text);
        ((UITextLabel *)form->GetControl(kWondersText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kWonders)->SetDisplayMode(kDisplayShown);
            form->GetControl(kWondersText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kWonders)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kWondersText)->SetDisplayMode(kDisplayShown);
        }

        U32 place = 0;

        if (EEGameVariant::Get(options.mGameVariant)->GetField_10c() == true) {
            for (index = 0; index < options.mGameVariant; index++) {
                if (EEGameVariant::Get(index)->GetField_10c() == true)
                    place++;
            }
        }
        ((UIComboBox *)form->GetControl(kVariant))->SetCurrentSelection(place);
        gResource->GetString(EEGameVariant::Get(options.mGameVariant)->GetField_cc(), text);
        ((UITextLabel *)form->GetControl(kVariantText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kVariant)->SetDisplayMode(kDisplayShown);
            form->GetControl(kVariantText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kVariant)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kVariantText)->SetDisplayMode(kDisplayShown);
        }

#ifdef PORT
        ((UIComboBox *)form->GetControl(kDifficulty))->SetCurrentSelection(DifficultyToLine(options.mDifficultyLevel));
        GetDifficultyName(DifficultyToLine(options.mDifficultyLevel), text);
#else
        ((UIComboBox *)form->GetControl(kDifficulty))->SetCurrentSelection(options.mDifficultyLevel);
        gResource->GetString(DAT_008afd3c[options.mDifficultyLevel], text);
#endif
        ((UITextLabel *)form->GetControl(kDifficultyText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kDifficulty)->SetDisplayMode(kDisplayShown);
            form->GetControl(kDifficultyText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kDifficulty)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kDifficultyText)->SetDisplayMode(kDisplayShown);
        }

        ((UIComboBox *)form->GetControl(kSpeed))->SetCurrentSelection(options.mGameSpeed);
        gResource->GetString(DAT_008afd5c[options.mGameSpeed], text);
        ((UITextLabel *)form->GetControl(kSpeedText))->SetText(text);
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kSpeed)->SetDisplayMode(kDisplayShown);
            form->GetControl(kSpeedText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kSpeed)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kSpeedText)->SetDisplayMode(kDisplayShown);
        }

        if (options.mRecordGame != ((UICheckBox *)form->GetControl(kRecordGame))->GetIsChecked())
            ((UICheckBox *)form->GetControl(kRecordGame))->SetChecked(options.mRecordGame);
        if (options.mRecordGame == true)
            ((UIBitmap *)form->GetControl(kRecordGameMark))->SetBitmap(gUIManager->GetCheckDownOn());
        else
            ((UIBitmap *)form->GetControl(kRecordGameMark))->SetBitmap(gUIManager->GetCheckDownOff());
        if (((UICheckBox *)form->GetControl(kRecordGame))->GetTextLabel() != NULL)
            ((UITextLabel *)form->GetControl(kRecordGameText))
                ->SetText(((UICheckBox *)form->GetControl(kRecordGame))->GetTextLabel()->GetText(0));
        else
            ((UITextLabel *)form->GetControl(kRecordGameText))->SetText("");
        form->GetControl(kRecordGame)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kRecordGameMark)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kRecordGameText)->SetDisplayMode(kDisplayHidden);

        if (options.mAllowCustomCivs != ((UICheckBox *)form->GetControl(kCustomCivs))->GetIsChecked())
            ((UICheckBox *)form->GetControl(kCustomCivs))->SetChecked(options.mAllowCustomCivs);
        if (options.mAllowCustomCivs == true)
            ((UIBitmap *)form->GetControl(kCustomCivsMark))->SetBitmap(gUIManager->GetCheckDownOn());
        else
            ((UIBitmap *)form->GetControl(kCustomCivsMark))->SetBitmap(gUIManager->GetCheckDownOff());
        if (((UICheckBox *)form->GetControl(kCustomCivs))->GetTextLabel() != NULL)
            ((UITextLabel *)form->GetControl(kCustomCivsText))
                ->SetText(((UICheckBox *)form->GetControl(kCustomCivs))->GetTextLabel()->GetText(0));
        else
            ((UITextLabel *)form->GetControl(kCustomCivsText))->SetText("");
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kCustomCivs)->SetDisplayMode(kDisplayShown);
            form->GetControl(kCustomCivsMark)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kCustomCivsText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kCustomCivs)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kCustomCivsMark)->SetDisplayMode(kDisplayShown);
            form->GetControl(kCustomCivsText)->SetDisplayMode(kDisplayShown);
        }

        if (options.mRevealMap != ((UICheckBox *)form->GetControl(kRevealMap))->GetIsChecked())
            ((UICheckBox *)form->GetControl(kRevealMap))->SetChecked(options.mRevealMap);
        if (options.mRevealMap == true)
            ((UIBitmap *)form->GetControl(kRevealMapMark))->SetBitmap(gUIManager->GetCheckDownOn());
        else
            ((UIBitmap *)form->GetControl(kRevealMapMark))->SetBitmap(gUIManager->GetCheckDownOff());
        if (((UICheckBox *)form->GetControl(kRevealMap))->GetTextLabel() != NULL)
            ((UITextLabel *)form->GetControl(kRevealMapText))
                ->SetText(((UICheckBox *)form->GetControl(kRevealMap))->GetTextLabel()->GetText(0));
        else
            ((UITextLabel *)form->GetControl(kRevealMapText))->SetText("");
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kRevealMap)->SetDisplayMode(kDisplayShown);
            form->GetControl(kRevealMapMark)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kRevealMapText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kRevealMap)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kRevealMapMark)->SetDisplayMode(kDisplayShown);
            form->GetControl(kRevealMapText)->SetDisplayMode(kDisplayShown);
        }

        if (options.mLockTeams != ((UICheckBox *)form->GetControl(kLockTeams))->GetIsChecked())
            ((UICheckBox *)form->GetControl(kLockTeams))->SetChecked(options.mLockTeams);
        if (options.mLockTeams == true)
            ((UIBitmap *)form->GetControl(kLockTeamsMark))->SetBitmap(gUIManager->GetCheckDownOn());
        else
            ((UIBitmap *)form->GetControl(kLockTeamsMark))->SetBitmap(gUIManager->GetCheckDownOff());
        if (((UICheckBox *)form->GetControl(kLockTeams))->GetTextLabel() != NULL)
            ((UITextLabel *)form->GetControl(kLockTeamsText))
                ->SetText(((UICheckBox *)form->GetControl(kLockTeams))->GetTextLabel()->GetText(0));
        else
            ((UITextLabel *)form->GetControl(kLockTeamsText))->SetText("");
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kLockTeams)->SetDisplayMode(kDisplayShown);
            form->GetControl(kLockTeamsMark)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kLockTeamsText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kLockTeams)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kLockTeamsMark)->SetDisplayMode(kDisplayShown);
            form->GetControl(kLockTeamsText)->SetDisplayMode(kDisplayShown);
        }

        if (options.mLockSpeed != ((UICheckBox *)form->GetControl(kLockSpeed))->GetIsChecked())
            ((UICheckBox *)form->GetControl(kLockSpeed))->SetChecked(options.mLockSpeed);
        if (options.mLockSpeed == true)
            ((UIBitmap *)form->GetControl(kLockSpeedMark))->SetBitmap(gUIManager->GetCheckDownOn());
        else
            ((UIBitmap *)form->GetControl(kLockSpeedMark))->SetBitmap(gUIManager->GetCheckDownOff());
        if (((UICheckBox *)form->GetControl(kLockSpeed))->GetTextLabel() != NULL)
            ((UITextLabel *)form->GetControl(kLockSpeedText))
                ->SetText(((UICheckBox *)form->GetControl(kLockSpeed))->GetTextLabel()->GetText(0));
        else
            ((UITextLabel *)form->GetControl(kLockSpeedText))->SetText("");
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            form->GetControl(kLockSpeed)->SetDisplayMode(kDisplayShown);
            form->GetControl(kLockSpeedMark)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kLockSpeedText)->SetDisplayMode(kDisplayHidden);
        } else {
            form->GetControl(kLockSpeed)->SetDisplayMode(kDisplayHidden);
            form->GetControl(kLockSpeedMark)->SetDisplayMode(kDisplayShown);
            form->GetControl(kLockSpeedText)->SetDisplayMode(kDisplayShown);
        }

        if (options.mCheatCodes != ((UICheckBox *)form->GetControl(kCheatCodes))->GetIsChecked())
            ((UICheckBox *)form->GetControl(kCheatCodes))->SetChecked(options.mCheatCodes);
        if (options.mCheatCodes == true)
            ((UIBitmap *)form->GetControl(kCheatCodesMark))->SetBitmap(gUIManager->GetCheckDownOn());
        else
            ((UIBitmap *)form->GetControl(kCheatCodesMark))->SetBitmap(gUIManager->GetCheckDownOff());
        if (((UICheckBox *)form->GetControl(kCheatCodes))->GetTextLabel() != NULL)
            ((UITextLabel *)form->GetControl(kCheatCodesText))
                ->SetText(((UICheckBox *)form->GetControl(kCheatCodes))->GetTextLabel()->GetText(0));
        else
            ((UITextLabel *)form->GetControl(kCheatCodesText))->SetText("");
        if (options.mGameType == kGameTypeRandomMap && isServer && !isReady) {
            if (!options.mField_408) {
                form->GetControl(kCheatCodes)->SetDisplayMode(kDisplayShown);
                form->GetControl(kCheatCodesMark)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kCheatCodesText)->SetDisplayMode(kDisplayHidden);
            }
        } else {
            if (!options.mField_408) {
                form->GetControl(kCheatCodes)->SetDisplayMode(kDisplayHidden);
                form->GetControl(kCheatCodesMark)->SetDisplayMode(kDisplayShown);
                form->GetControl(kCheatCodesText)->SetDisplayMode(kDisplayShown);
            }
        }

#ifdef PORT
        ShowRules(form, options.mDifficultyLevel, options.mGameType == kGameTypeRandomMap && isServer && !isReady);
#endif
        ((UICheckBox *)form->GetControl(kVictory))->SetChecked(true);
        form->GetControl(kVictory)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kVictoryMark)->SetDisplayMode(kDisplayHidden);
        form->GetControl(kVictoryText)->SetDisplayMode(kDisplayHidden);
    }
    SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
}

void FUN_005ce1ec()
{
    EEPlayerOptions host;

    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadLock();
    host = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];
    FUN_005cd0f3(EEWorld::DAT_00918300.GetGameOptions(), host);
    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadUnlock();
}

// Shows all of it
static void FUN_005ce239()
{
    EEPlayerOptions player;
    EEPlayerOptions host;

    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadLock();
    host = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];
    for (U32 i = 0; i < kNumPlayerOptions; i++) {
        player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
        FUN_005cc14a(player, host, kAllPlayerOptions);
    }
    FUN_005cd0f3(EEWorld::DAT_00918300.GetGameOptions(), host);
    EEWorld::DAT_00918300.GetGameOptions().mLock->ReadUnlock();
    FUN_005cacb8();
}

// The list of the last epoch has those from the first on
static void FUN_005ce2c4()
{
    UWideString text;
    UIComboBox *start = (UIComboBox *)gUIManager->GetFormByID(kFormGameSetup)->GetControl(kEpochStart);
    U32 index;

    if (start->GetCurrentSelection(index) == keseOK) {
        UIComboBox *end = (UIComboBox *)start->GetForm()->GetControl(kEpochEnd);
        S32 wanted = index == kNoEpoch ? 0 : index;
        S32 first = kNumEpochs - end->GetListBox()->GetLineCount();
        S32 i;

        if (wanted > first) {
            for (i = first; i < wanted; i++)
                end->DeleteLine(0);
        } else if (wanted < first) {
            for (i = first - 1; i >= wanted; i--) {
                gResource->GetString(kStringEpochs + i, text);
                end->InsertLine(text, 0);
            }
        }
    }
}

void FUN_005ce384(const unsigned char &slot, const unsigned char &percent)
{
    EEPlayerOptions player;
    UIForm *form = gUIManager->GetFormByID(kFormGameSetup);
    UWideString text;

    if (gUIManager->IsFormVisible(form) == true) {
        if (slot > 0 && slot < kNumPlayerOptions) {
            if (percent == 100 || percent == 0) {
                form->GetControl(kFileProgress + slot)->SetDisplayMode(kDisplayHidden);
                if (percent == 100 && DAT_0091984c->IsServer() == true) {
                    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
                    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[slot];
                    player.mField_30 = 0;
                    EEWorld::DAT_00918300.GetGameOptions().mPlayers[slot] = player;
                    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
                }
            } else if (form == gUIManager->GetCurrentForm()) {
                UITextLabel *label = (UITextLabel *)form->GetControl(kFileProgress + slot);

                sprintf(text, "%d", percent);
                label->SetText(text);
                label->SetDisplayMode(kDisplayShown);
            }
        }
    }
}

// --- the form --------------------------------------------------------------------------

S32 EEUIELEActivateMultiPlayerServer::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetEntityGroup(kGroupSettings)->Disable();
    FUN_005ce77d(form);

    UIEvent *cancel = new EEUIELECancel;

    form->GetControl(kCancel)->SetTriggerEvent(kTriggerButtonUp, cancel);
    cancel->Dereference();

    UIEvent *start = new EEUIELEStart;

    form->GetControl(kStart)->SetTriggerEvent(kTriggerButtonUp, start);
    start->Dereference();

    UIEvent *chat = new EEUIELEChat;

    form->GetControl(kChatLine)->SetTriggerEvent(kTriggerEnter, chat);
    chat->Dereference();

    UIEvent *focus = new EEUIELEChatKeyboardFocus;

    form->SetFormKeyboardCapturedEvent(focus);
    focus->Dereference();
    form->GetControl(kStart)->SetDisplayMode(kDisplayShown);
    ((EEServer *)DAT_0091984c)->StartPing();
    form->SetTabStop(kChatLine);
    form->GetBackgroundByID(kBackgroundSeveral)->SetVisibility(true);
    form->GetBackgroundByID(kBackgroundSingle)->SetVisibility(false);
    form->GetControl(kCheatCodes)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kCheatCodesText)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kCheatCodesMark)->SetDisplayMode(kDisplayHidden);

    UIBlinkingButton *lagging = (UIBlinkingButton *)form->GetControl(kLagging);

    lagging->SetIsBlinking(true);
    lagging->SetDisplayMode(kDisplayHidden);
#ifdef PORT
    if (NetworkIsInternet()) {
        std::string code = NetworkWaitForCode(3000);
        EEAction *line = new EEAAddChatMessage(
            UWideString((code.empty() ? "The server for internet games doesn't answer." : "Others can join by this code: " + code).c_str()), true);

        gUserInterfaceThread->FUN_0066192f(line);
        line->Dereference();
    }
#endif
    return 0;
}

S32 EEUIELEChatKeyboardFocus::ProcessEvent(UIForm *form, UIEntity *)
{
    if (!form->GetIsKeyboardCaptured())
        form->SetTabStop(kChatLine);
    return 0;
}

// Fills the lists
static void FUN_005ce77d(UIForm *form)
{
    UWideString text;
    U32 i;
    U32 j;

    for (i = 0; i < kNumPlayerOptions; i++) {
        for (j = 1; j <= kNumCitizenBonuses; j++) {
            sprintf(text, "%d", j);
            ((UIComboBox *)form->GetControl(kCitizenBonus + i))->AppendLine(text);
        }
    }
    for (i = 0; i < kNumPlayerOptions; i++) {
        ((UIComboBox *)form->GetControl(kTeam + i))->AppendLine(UWideString("-"));
        for (j = 1; j <= kNumTeams; j++) {
            sprintf(text, "%d", j);
            ((UIComboBox *)form->GetControl(kTeam + i))->AppendLine(text);
        }
    }
#ifdef PORT
    for (i = 0; i < kRandomMapSizes; i++)
        ((UIComboBox *)form->GetControl(kMapSize))->AppendLine(GetMapSizeName(i));
#else
    for (i = kStringMapSizes; i <= kStringMapSizes + kNumMapSizes - 1; i++) {
        gResource->GetString(i, text);
        ((UIComboBox *)form->GetControl(kMapSize))->AppendLine(text);
    }
#endif

    U32 count = FUN_0066d5bc();

    for (i = 0; i < count; i++)
        ((UIComboBox *)form->GetControl(kMapType))->AppendLine(UWideString((const char *)FUN_0066d5d7(i)));
    for (i = 0; i < EEStartingResources::FUN_0052577b(); i++) {
        U32 name = EEStartingResources::FUN_00526bc1(i)->mNameString;

        gResource->GetString(name, text);
        ((UIComboBox *)form->GetControl(kResources))->AppendLine(text);
    }
    for (i = 0; i <= kNumEpochs; i++) {
        gResource->GetString(kStringEpochs + i, text);
        ((UIComboBox *)form->GetControl(kEpochStart))->AppendLine(text);
    }
    for (i = 0; i < kNumEpochs; i++) {
        gResource->GetString(kStringEpochs + i, text);
        ((UIComboBox *)form->GetControl(kEpochEnd))->AppendLine(text);
    }
    for (i = DAT_00917bb0.GetField_10(kRowUnitLimit); i <= DAT_00917bb0.GetField_14(kRowUnitLimit); i += kUnitLimitStep) {
        sprintf(text, "%d", i);
        ((UIComboBox *)form->GetControl(kUnitLimit))->AppendLine(text);
    }
    gResource->GetString(kStringNoWonders, text);
    ((UIComboBox *)form->GetControl(kWonders))->AppendLine(text);
    for (i = 1; i <= DAT_00917bb0.GetField_10(kRowWonders); i++) {
        sprintf(text, "%d", i);
        ((UIComboBox *)form->GetControl(kWonders))->AppendLine(text);
    }
    for (i = 0; i < EEGameVariant::FUN_00525763(); i++) {
        EEGameVariant *variant = EEGameVariant::Get(i);

        if (variant->GetField_10c() == true) {
            gResource->GetString(variant->GetField_cc(), text);
            ((UIComboBox *)form->GetControl(kVariant))->AppendLine(text);
        }
    }
#ifdef PORT
    for (i = 0; i < kDifficultyCount; i++) {
        GetDifficultyName(i, text);
#else
    for (i = 0; i < sizeof DAT_008afd3c / sizeof *DAT_008afd3c; i++) {
        gResource->GetString(DAT_008afd3c[i], text);
#endif
        ((UIComboBox *)form->GetControl(kDifficulty))->AppendLine(text);
    }
    for (i = 0; i < sizeof DAT_008afd5c / sizeof *DAT_008afd5c; i++) {
        gResource->GetString(DAT_008afd5c[i], text);
        ((UIComboBox *)form->GetControl(kSpeed))->AppendLine(text);
    }
    for (i = 0; i < sizeof DAT_008afd6c / sizeof *DAT_008afd6c; i++) {
        gResource->GetString(DAT_008afd6c[i], text);
        ((UIComboBox *)form->GetControl(kGameType))->AppendLine(text);
    }
#ifdef PORT
    for (i = 0; i < kRuleCount; i++)
        ((UICheckBox *)form->GetControl(sRuleBoxes[i][0]))->SetText(UWideString(kRuleBoxes[i].mName), NULL);
#endif
    for (i = 0; i < kNumPlayerOptions; i++)
        DAT_009411c8[i] = 0;
    SPEND(2, EEWorld::DAT_00918300.mUnknown9c0.size());
}

S32 EEUIELEActivateMultiPlayerClient::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetEntityGroup(kGroupSettings)->Disable();
    FUN_005ce77d(form);

    UIEvent *cancel = new EEUIELECancel;

    form->GetControl(kCancel)->SetTriggerEvent(kTriggerButtonUp, cancel);
    cancel->Dereference();

    UIEvent *chat = new EEUIELEChat;

    form->GetControl(kChatLine)->SetTriggerEvent(kTriggerEnter, chat);
    chat->Dereference();

    UIEvent *focus = new EEUIELEChatKeyboardFocus;

    form->SetFormKeyboardCapturedEvent(focus);
    focus->Dereference();
    form->GetControl(kStart)->SetDisplayMode(kDisplayHidden);
    form->SetTabStop(kChatLine);
    form->GetBackgroundByID(kBackgroundSeveral)->SetVisibility(true);
    form->GetBackgroundByID(kBackgroundSingle)->SetVisibility(false);
    form->GetControl(kCheatCodes)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kCheatCodesText)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kCheatCodesMark)->SetDisplayMode(kDisplayHidden);

    UIBlinkingButton *lagging = (UIBlinkingButton *)form->GetControl(kLagging);

    lagging->SetIsBlinking(true);
    lagging->SetDisplayMode(kDisplayHidden);
    if (DAT_00919850 != NULL)
        DAT_00919850->FUN_004ca0fa();
    return 0;
}

S32 EEUIELEActivateSinglePlayer::ProcessEvent(UIForm *form, UIEntity *)
{
    form->GetEntityGroup(kGroupSettings)->Disable();
    FUN_005ce77d(form);

    UIEvent *cancel = new EEUIELECancel;

    form->GetControl(kCancel)->SetTriggerEvent(kTriggerButtonUp, cancel);
    cancel->Dereference();

    UIEvent *start = new EEUIELEStart;

    form->GetControl(kStart)->SetTriggerEvent(kTriggerButtonUp, start);
    start->Dereference();
    form->GetControl(kChatLine)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kChatList)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kChatControl1)->SetDisplayMode(kDisplayHidden);
    form->GetControl(kChatControl6)->SetDisplayMode(kDisplayHidden);
    form->SetFormKeyboardCapturedEvent(NULL);
    form->GetControl(kStart)->SetDisplayMode(kDisplayShown);
    form->GetBackgroundByID(kBackgroundSeveral)->SetVisibility(false);
    form->GetBackgroundByID(kBackgroundSingle)->SetVisibility(true);

    UIBlinkingButton *lagging = (UIBlinkingButton *)form->GetControl(kLagging);

    lagging->SetIsBlinking(true);
    lagging->SetDisplayMode(kDisplayHidden);
    return 0;
}

// --- the game's settings ---------------------------------------------------------------

S32 EEUIELEGameRevealMap::ProcessEvent(UIForm *, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    if (box->GetIsChecked() != EEWorld::DAT_00918300.GetGameOptions().mRevealMap) {
        NEMessage *message = new EEMGameOptions(kGameOptionRevealMap, box->GetIsChecked() == true, UWideString(""));

        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        EEWorld::DAT_00918300.GetGameOptions().mRevealMap = box->GetIsChecked() == true;
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

S32 EEUIELEGameTeamIslands::ProcessEvent(UIForm *, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    if (box->GetIsChecked() != EEWorld::DAT_00918300.GetGameOptions().mAllowCustomCivs) {
        NEMessage *message = new EEMGameOptions(kGameOptionAllowCustomCivs, box->GetIsChecked() == true, UWideString(""));

        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        EEWorld::DAT_00918300.GetGameOptions().mAllowCustomCivs = box->GetIsChecked() == true;
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

S32 EEUIELEGameRecordGames::ProcessEvent(UIForm *, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    if (box->GetIsChecked() != EEWorld::DAT_00918300.GetGameOptions().mRecordGame) {
        NEMessage *message = new EEMGameOptions(kGameOptionRecordGame, box->GetIsChecked() == true, UWideString(""));

        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        EEWorld::DAT_00918300.GetGameOptions().mRecordGame = box->GetIsChecked() == true;
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

S32 EEUIELEGameLockTeams::ProcessEvent(UIForm *, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    if (box->GetIsChecked() != EEWorld::DAT_00918300.GetGameOptions().mLockTeams) {
        NEMessage *message = new EEMGameOptions(kGameOptionLockTeams, box->GetIsChecked() == true, UWideString(""));

        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        EEWorld::DAT_00918300.GetGameOptions().mLockTeams = box->GetIsChecked() == true;
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

S32 EEUIELEGameCheatCodes::ProcessEvent(UIForm *, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    if (box->GetIsChecked() != EEWorld::DAT_00918300.GetGameOptions().mCheatCodes) {
        NEMessage *message = new EEMGameOptions(kGameOptionCheatCodes, box->GetIsChecked() == true, UWideString(""));

        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        EEWorld::DAT_00918300.GetGameOptions().mCheatCodes = box->GetIsChecked() == true;
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

S32 EEUIELEGameLockSpeed::ProcessEvent(UIForm *, UIEntity *entity)
{
    UICheckBox *box = (UICheckBox *)entity;

    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
    if (box->GetIsChecked() != EEWorld::DAT_00918300.GetGameOptions().mLockSpeed) {
        NEMessage *message = new EEMGameOptions(kGameOptionLockSpeed, box->GetIsChecked() == true, UWideString(""));

        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
        EEWorld::DAT_00918300.GetGameOptions().mLockSpeed = box->GetIsChecked() == true;
    }
    EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    return 0;
}

S32 EEUIELEGameMapSize::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        if (index != EEWorld::DAT_00918300.GetGameOptions().mMapSize) {
            NEMessage *message = new EEMGameOptions(kGameOptionMapSize, index, UWideString(""));

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            EEWorld::DAT_00918300.GetGameOptions().mMapSize = index;
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}

S32 EEUIELEGameType::ProcessEvent(UIForm *form, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    EEPlayerOptions player;
    EEPlayerOptions host;
    EEGameOptions options;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        switch (index) {
        case 0:
            if (EEWorld::DAT_00918300.GetGameOptions().mGameType != kGameTypeRandomMap) {
                NEMessage *message = new EEMGameOptions(kGameOptionGameType, kGameTypeRandomMap, UWideString(""));

                DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
                options = EEWorld::DAT_00918300.GetGameOptions();
                options.mGameType = kGameTypeRandomMap;
                EEWorld::DAT_00918300.GetGameOptions() = options;
                host = EEWorld::DAT_00918300.GetGameOptions().mPlayers[0];
                FUN_005cd0f3(options, host);
                for (U32 i = 0; i < kNumPlayerOptions; i++) {
                    player = EEWorld::DAT_00918300.GetGameOptions().mPlayers[i];
                    FUN_005cc14a(player, host, kAllPlayerOptions);
                }
            }
            break;
        case 2: {
            UIEvent *event = new EEUIELEOpenLoadScenarioGame;

            form->GetManager()->GetFormByID(kFormLoad)->SetFormOpenEvent(event);
            form->GetManager()->Push(form->GetManager()->GetFormByID(kFormLoad));

            U32 type = EEWorld::DAT_00918300.GetGameOptions().mGameType;

            ((EEUIELECancelLoad *)form->GetManager()->GetCurrentForm()->GetControl(kLoadCancel)
                 ->GetTriggerEvent(kTriggerButtonUp))->mGameType = type;
            break;
        }
        case 1: {
            UIEvent *event = new EEUIELEOpenLoadSavedGame;

            form->GetManager()->GetFormByID(kFormLoad)->SetFormOpenEvent(event);
            form->GetManager()->Push(form->GetManager()->GetFormByID(kFormLoad));

            U32 type = EEWorld::DAT_00918300.GetGameOptions().mGameType;

            ((EEUIELECancelLoad *)form->GetManager()->GetCurrentForm()->GetControl(kLoadCancel)
                 ->GetTriggerEvent(kTriggerButtonUp))->mGameType = type;
            break;
        }
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}

S32 EEUIELEGameSpeed::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        if (index != EEWorld::DAT_00918300.GetGameOptions().mGameSpeed) {
            NEMessage *message = new EEMGameOptions(kGameOptionGameSpeed, index, UWideString(""));

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            EEWorld::DAT_00918300.GetGameOptions().mGameSpeed = index;
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}

#ifdef PORT
S32 EEUIELEGameRule::ProcessEvent(UIForm *, UIEntity *entity)
{
    EEGameOptions &options = EEWorld::DAT_00918300.GetGameOptions();

    options.mLock->WriteLock();
    U32 level = ((UICheckBox *)entity)->GetIsChecked() ? options.mDifficultyLevel | mRule : options.mDifficultyLevel & ~mRule;
    if (level != options.mDifficultyLevel) {
        DAT_00918ea8.mValues.mDifficultyLevel = level;
        DAT_0091984c->ProcessGuaranteedLocalUserInput(new EEMGameOptions(kGameOptionDifficultyLevel, level, UWideString("")),
                                                      kNESlotAll);
        options.mDifficultyLevel = level;
    }
    options.mLock->WriteUnlock();
    return 0;
}
#endif

S32 EEUIELEGameDifficulty::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
#ifdef PORT
        index = LineToDifficulty(index);
#endif
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
#ifdef PORT
        index |= EEWorld::DAT_00918300.GetGameOptions().mDifficultyLevel & kRules;
#endif
        if (index != EEWorld::DAT_00918300.GetGameOptions().mDifficultyLevel) {
#ifdef PORT
            DAT_00918ea8.mValues.mComputerPlayerDifficultyLevel = index & kDifficultyMask;
#else
            DAT_00918ea8.mValues.mComputerPlayerDifficultyLevel = index;
#endif
            DAT_00918ea8.mValues.mDifficultyLevel = index;
            NEMessage *message = new EEMGameOptions(kGameOptionDifficultyLevel, index, UWideString(""));

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            EEWorld::DAT_00918300.GetGameOptions().mDifficultyLevel = index;
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}

// The list has only those that can be chosen
S32 EEUIELEGameVariant::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    U32 line = 0;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        for (U32 i = 0;; i++) {
            if (EEGameVariant::Get(i)->GetField_10c() == true) {
                if (line == index) {
                    if (i != EEWorld::DAT_00918300.GetGameOptions().mGameVariant) {
                        NEMessage *message = new EEMGameOptions(kGameOptionGameVariant, i, UWideString(""));

                        DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
                        EEWorld::DAT_00918300.GetGameOptions().mGameVariant = i;
                    }
                    break;
                }
                line++;
            }
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    SPEND(1, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

S32 EEUIELEGameWondersForVictory::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        if (index != EEWorld::DAT_00918300.GetGameOptions().mWondersForVictory) {
            NEMessage *message = new EEMGameOptions(kGameOptionWondersForVictory, index, UWideString(""));

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            EEWorld::DAT_00918300.GetGameOptions().mWondersForVictory = index;
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}

S32 EEUIELEGameUnitLimit::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();

        U32 limit = EEWorld::DAT_00918300.GetGameOptions().mGameUnitLimit;

        if (index != (limit - DAT_00917bb0.GetField_10(kRowUnitLimit)) / kUnitLimitStep) {
            NEMessage *message = new EEMGameOptions(kGameOptionGameUnitLimit, index * kUnitLimitStep + DAT_00917bb0.GetField_10(kRowUnitLimit), UWideString(""));

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            EEWorld::DAT_00918300.GetGameOptions().mGameUnitLimit = DAT_00917bb0.GetField_10(kRowUnitLimit) + index * kUnitLimitStep;
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    SPEND(3, EEWorld::DAT_00918300.mUnknown9c0.size());
    return 0;
}

// The list begins with the first epoch of the game
S32 EEUIELEEpochEnd::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        if (EEWorld::DAT_00918300.GetGameOptions().mStartingEpoch != kNoEpoch)
            index += EEWorld::DAT_00918300.GetGameOptions().mStartingEpoch;
        if (index != EEWorld::DAT_00918300.GetGameOptions().mEndingEpoch) {
            NEMessage *message = new EEMGameOptions(kGameOptionEndingEpoch, index, UWideString(""));

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            EEWorld::DAT_00918300.GetGameOptions().mEndingEpoch = index;
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}

S32 EEUIELEGameEpochStart::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        if (index != EEWorld::DAT_00918300.GetGameOptions().mStartingEpoch) {
            FUN_005ce2c4();
            NEMessage *message = new EEMGameOptions(kGameOptionStartingEpoch, index, UWideString(""));

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);

            EEWorld::DAT_00918300.GetGameOptions().mStartingEpoch = index;
            if (index >= kNumEpochs)
                index = 0;
            if (EEWorld::DAT_00918300.GetGameOptions().mEndingEpoch < index) {
                NEMessage *message = new EEMGameOptions(kGameOptionEndingEpoch, index, UWideString(""));

                DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
                EEWorld::DAT_00918300.GetGameOptions().mEndingEpoch = index;
            }
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}

S32 EEUIELEGameResources::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    UWideString unused;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();
        if (index != EEWorld::DAT_00918300.GetGameOptions().mStartingResources) {
            NEMessage *message = new EEMGameOptions(kGameOptionStartingResources, index, UWideString(""));

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            EEWorld::DAT_00918300.GetGameOptions().mStartingResources = index;
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}

S32 EEUIELEGameMapType::ProcessEvent(UIForm *, UIEntity *entity)
{
    UIComboBox *list = (UIComboBox *)entity;
    UWideString name;
    U32 index;

    if (list->GetCurrentSelection(index) == keseOK) {
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteLock();

        UWideString &mapType = EEWorld::DAT_00918300.GetGameOptions().mMapType;

        name = FUN_0066d650(index);
        if (name != mapType) {
            NEMessage *message = new EEMGameOptions(kGameOptionMapType, index, name);

            DAT_0091984c->ProcessGuaranteedLocalUserInput(message, kNESlotAll);
            mapType = name;
        }
        EEWorld::DAT_00918300.GetGameOptions().mLock->WriteUnlock();
    }
    return 0;
}
