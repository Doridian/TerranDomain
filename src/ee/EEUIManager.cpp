// EEUIManager: makes the forms of the game, and the events that the interface's database names by a number
#include "EEUIManager.h"
#include "EEGameState.h"
#include "EEUserInterface.h"
#include "Class_0052aa81.h"
#include "EECBUIListBox.h"
#include "EEGameOptions.h"
#include "EEGraphics.h"
#include "EEMessages.h"
#include "EEServer.h"
#include "EEUIBGenericBackground.h"
#include "EEUIBSavedGroup.h"
#include "EEUICChatLine.h"
#include "EEUICCommandUnits.h"
#include "EEUICPing.h"
#include "EEUICPortrait.h"
#include "EEUICSelectUnits.h"
#include "EEUICUnitIconBar.h"
#include "EEUICWonNetGamesBox.h"
#include "EEUICWonNetRoomsBox.h"
#include "EEUICWonNetStatBox.h"
#include "EEUIEGameSetupEvents.h"
#include "EEUIEMainGameEvents.h"
#include "EEUIEvents.h"
#include "EEUIFError.h"
#include "EEUIFMGAttribute.h"
#include "EEUIFMGErrorLog.h"
#include "EEUIFMGStatusBar.h"
#include "EEUIFMGStatusButton.h"
#include "EEUIFMainGame.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIMiniMap.h"
#include "EEUIPGSLineGraph.h"
#include "EEWorld.h"
#include "EEWorldTable.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"
#include "../common/Spend.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEWindow.h"
#include "../lle/ISEntity.h"
#include "../lle/ISKeyboard.h"
#include "../lle/InputSystem.h"
#include "../lle/TMTimer.h"
#include "../lle/TSLocks.h"
#include "../lle/UIBackgroundTable.h"
#include "../lle/UIControlsTable.h"
#include "../lle/UIGraph.h"
#include "../lle/UResourceFile.h"
#include "../lle/UWideString.h"
#ifdef PORT
#include "../../port/Comforts.h"
#endif

#include <windows.h>
#ifdef PORT
#include "../common/Look.h"
#endif

const U32 kBackgroundGeneric = 101;             // the type of a background that is the game's own (our name)
const U32 kWorldEditorCivilization = 48;        // the row with every player's in the scenario editor (these three: our names)
const S32 kStringEditorPlayer = 0x5048;
const S32 kStringEditorComputer = 0x7621;

static UIEvent *FUN_00659f31(UIForm *, U32 id);
static UIEvent *FUN_0065a1a5(UIManager *, U32 id);
static UIEvent *FUN_0065a46d(UIForm *form, U32 id);
static UIEvent *FUN_0065a81e(UIForm *, U32 id);
static UIEvent *FUN_0065a9e6(UIForm *, U32 id);
static UIEvent *FUN_0065abe0(UIForm *, U32 id);
static UIEvent *FUN_0065ac0d(UIForm *, U32 id);
static UIEvent *FUN_0065af3a(UIForm *, U32 id);
static UIEvent *FUN_0065b496(UIForm *, U32 id);
static UIEvent *FUN_0065b684(UIForm *, U32 id);
static UIEvent *FUN_0065b7da(UIForm *, U32 id);
static UIEvent *FUN_0065ba24(UIForm *, U32 id);
static UIEvent *FUN_0065bbe6(UIForm *form, U32 id);
static UIEvent *FUN_0065bcbd(UIForm *, U32 id);
static UIEvent *FUN_0065bdb8(UIForm *form, U32 id);
static UIEvent *FUN_0065c5ee(UIForm *, U32 id);

EEUIManager::EEUIManager(GERasterizer *rasterizer, U32 numberOfSurfaces, U32 screen, const UString &)
    : UIManager(rasterizer, gSoundManager, numberOfSurfaces, DAT_00918ea8.mValues.mTextureBitDepth, gResource, screen)
{
    UIEvent *event;

    RegisterControlEventCallback(FUN_0065a9e6);
    RegisterControlEventCallback(FUN_0065abe0);
    RegisterControlEventCallback(FUN_0065ac0d);
    RegisterControlEventCallback(FUN_00659f31);
    RegisterControlEventCallback(FUN_0065a46d);
    RegisterControlEventCallback(FUN_0065af3a);
    RegisterControlEventCallback(FUN_0065b496);
    RegisterControlEventCallback(FUN_0065b684);
    RegisterControlEventCallback(FUN_0065b7da);
    RegisterControlEventCallback(FUN_0065ba24);
    RegisterControlEventCallback(FUN_0065bbe6);
    RegisterControlEventCallback(FUN_0065bcbd);
    RegisterControlEventCallback(FUN_0065bdb8);
    RegisterControlEventCallback(FUN_00659f31);
    RegisterControlEventCallback(FUN_0065c5ee);
    RegisterControlEventCallback(FUN_0065a81e);
    RegisterFormEventCallback(FUN_0065a1a5);
    LoadDatabase(DAT_0091978c, UString());
#ifdef PORT
    AddRuleBoxes(GetFormByID(26));
    ComfortsAddNumbers(GetFormByID(11));
#endif
    mUnknown12c = (EEUIFMainGame *)GetFormByID(11);
    mUnknown13c = false;
    mUnknown130 = NULL;
    mUnknown13d = false;
    SetMusicVolume(!DAT_00918ea8.mValues.mMusicEnabled ? 0.0f : DAT_00918ea8.mValues.mMusicVolume);
    mUnknown138 = 0;
    event = new EEUIESLEActivateForm;
    GetFormByID(3)->SetFormActivateEvent(event);
    event->Dereference();
}

EEUIManager::~EEUIManager()
{
    delete mUnknown130;
    mUnknown12c = NULL;
}

// the game's settings
static UIEvent *FUN_00659f31(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    if (id >= 45 && id < 252) {
        switch (id) {
        case 46:
            event = new EEUIEGSECancel;
            break;
        case 47:
            event = new EEUIEGSERestoreDefault;
            break;
        case 48:
            event = new EEUIEGSEVideoTab;
            break;
        case 49:
            event = new EEUIEGSEAudioTab;
            break;
        case 50:
            event = new EEUIEGSEInterfaceTab;
            break;
        case 72:
            event = new EEUIEGSEVideoCardComboBox;
            break;
        case 73:
            event = new EEUIEGSERenderingSystemListBox;
            break;
        case 74:
            event = new EEUIEGSEMusicVolumeSlider;
            break;
        case 75:
            event = new EEUIEGSESoundVolumeSlider;
            break;
        case 76:
        case 77:
        case 78:
            event = new EEUIEGSEMusicQualityRadio;
            break;
        case 84:
            event = new EEUIEGSETestSoundVolume;
            break;
        case 214:
        case 215:
        case 216:
        case 217:
        case 218:
            event = new EEUIEGSEGraphicsQuality;
            break;
        case 220:
        case 221:
        case 222:
        case 223:
        case 224:
        case 225:
        case 226:
        case 227:
        case 228:
        case 229:
        case 230:
        case 231:
        case 232:
        case 233:
        case 234:
        case 235:
        case 236:
        case 237:
        case 238:
        case 239:
        case 250:
        case 251:
            event = new EEUIEGSEAdvancedGraphicsSettingsChanged;
            break;
        }
    }
    return event;
}

// all of the forms' own events: they open, close or are shown
static UIEvent *FUN_0065a1a5(UIManager *, U32 id)
{
    UIEvent *event = NULL;

    switch (id) {
    case 1:
        event = new EEUIEMSEOpen;
        break;
    case 3:
        event = new EEUIECEOpenChat;
        break;
    case 4:
        event = new EEUIECECloseChat;
        break;
    case 5:
    case 6:
        event = new EEUIECECancel;
        break;
    case 8:
        event = new EEUIEWNSOpen;
        break;
    case 7:
        event = new EEUIESIEOpen;
        break;
    case 10:
        event = new EEUIESIEClose;
        break;
    case 12:
        event = new EEUIESCLEOpen;
        break;
    case 11:
        event = new EEUIESPLEOpen;
        break;
    case 9:
        event = new EEUIESSEOpen;
        break;
    case 13:
        event = new EEUIEPGSEOpen;
        break;
    case 14:
        event = new EEUIEPGSEClose;
        break;
    case 15:
        event = new EEUIEDSOpen;
        break;
    case 16:
        event = new EEUIECEOpen;
        break;
    case 17:
        event = new EEUIECEClose;
        break;
    case 18:
        event = new EEUIECLEOpenChatLog;
        break;
    case 19:
    case 20:
        event = new EEUIECLEMousePressed;
        break;
    }
    return event;
}

// saving and loading, of games and of scenarios
static UIEvent *FUN_0065a46d(UIForm *form, U32 id)
{
    EEUIManager *manager = (EEUIManager *)form->GetManager();
    UIEvent *event = NULL;

    switch (id) {
    case 11:
    case 12:
        event = new EEUIESLEDeleteFile(form->GetControl(4));
        break;
    case 13:
    case 17:
        if (EEWorld::DAT_00918300.mUnknownb97 != true && gUIManager->mUnknown13c)
            event = new EEUIESLELoadFile(DAT_00919718, "Scenarios\\", manager->mUnknown130);
        else
            event = new EEUIESLELoadFile(DAT_00919728, "Saved Games\\", manager->mUnknown12c);
        break;
    case 14:
    case 18:
    case 19:
        if (manager->mUnknown13c == true) {
            if (EEWorld::DAT_00918300.mUnknownb97 == true)
                event = new EEUIESLESaveFile(DAT_00919718, UString("data\\") + UString("Scenarios\\"), manager->mUnknown12c);
            else
                event = new EEUIESLESaveFile(DAT_00919718, UString("data\\") + UString("Scenarios\\"), manager->mUnknown130);
        } else {
            if (EEWorld::DAT_00918300.mUnknownb97 == true)
                event = new EEUIESLESaveFile(DAT_00919728, UString(""), manager->mUnknown12c);
            else
                event = new EEUIESLESaveFile(DAT_00919728, UString(""), manager->mUnknown130);
        }
        break;
    case 16:
        event = new EEUIESLECancelSave;
        break;
    case 15:
        if (!EEWorld::DAT_00918300.mUnknownb97)
            event = new EEUIECancel(manager->mUnknown130);
        else
            event = new EEUIECancel(manager->mUnknown12c);
        break;
    case 20:
        event = new EEUIESLDisplayNewFile;
        break;
    }
    return event;
}

// the panel for testing sounds
static UIEvent *FUN_0065a81e(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    switch (id) {
    case 107:
        event = new EEDSUIAdjustCommandSoundOne;
        break;
    case 108:
        event = new EEDSUIAdjustCommandSoundTwo;
        break;
    case 109:
        event = new EEDSUIAdjustCreatedSound;
        break;
    case 110:
        event = new EEDSUIAdjustDyingSound;
        break;
    case 111:
        event = new EEDSUIAdjustSelectedSoundOne;
        break;
    case 112:
        event = new EEDSUIAdjustSelectedSoundTwo;
        break;
    case 113:
        event = new EEDSUIAdjustAttackSoundOne;
        break;
    case 114:
        event = new EEDSUIAdjustAttackSoundTwo;
        break;
    case 115:
        event = new EEDSUIAdjustWalkSoundOne;
        break;
    case 116:
        event = new EEDSUIAdjustWalkSoundTwo;
        break;
    case 117:
        event = new EEDSUIHideDebugSoundPanel;
        break;
    }
    return event;
}

// the campaign editor
static UIEvent *FUN_0065a9e6(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    if (id >= 190 && id <= 202) {
        switch (id) {
        case 190:
            event = new EEUIECEAddScenario;
            break;
        case 191:
            event = new EEUIECECampaignDelete;
            break;
        case 192:
            event = new EEUIECECampaignNameChanged;
            break;
        case 193:
            event = new EEUIECECampaignSave;
            break;
        case 194:
            event = new EEUIECECampaignSelected;
            break;
        case 195:
            event = new EEUIECEMoveScenarioUp;
            break;
        case 196:
            event = new EEUIECEMoveScenarioDown;
            break;
        case 197:
            event = new EEUIECERemoveScenario;
            break;
        case 198:
            event = new EEUIECEMainScreen;
            break;
        case 199:
            event = new EEUIECEScenarioEditorOpen;
            break;
        case 200:
            event = new EEUIECEPasswordEntered;
            break;
        case 201:
            event = new EEUIECEPasswordEntered;
            break;
        case 202:
            event = new EEUIECECampaignNew;
            break;
        }
    }
    return event;
}

// the chat log
static UIEvent *FUN_0065abe0(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    switch (id) {
    case 213:
        event = new EEUIECLECloseChatLog;
        break;
    }
    return event;
}

// the civilization builder
static UIEvent *FUN_0065ac0d(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    switch (id) {
    case 52:
        event = new EEUIECBSaveNameSelected;
        break;
    case 62:
        event = new EEUIECBCancelChangeName;
        break;
    case 65:
        event = new EEUIECBShowLoadCivDialog;
        break;
    case 66:
        event = new EEUIECBCancelLoadCivDialog;
        break;
    case 63:
        event = new EEUIECBShowSaveCivDialog;
        break;
    case 64:
        event = new EEUIECBCancelSaveCivDialog;
        break;
    case 55:
        event = new EEUIECBPurchasedUpgradeSelected;
        break;
    case 56:
        event = new EEUIECBPotentialUpgradeSelected;
        break;
    case 57:
        event = new EEUIECBUpgradePurchaseAttempt;
        break;
    case 58:
        event = new EEUIECBUpgradeReturned;
        break;
    case 59:
        event = new EEUIECBUpdateControls;
        break;
    case 61:
        event = new EEUIECBCancelChanges;
        break;
    case 60:
        event = new EEUIECBAcceptChanges;
        break;
    case 123:
        event = new EEUIECBShowChangeNameDialog;
        break;
    case 54:
    case 121:
        event = new EEUIECBAcceptSaveCivilization;
        break;
    case 53:
    case 120:
        event = new EEUIECBAcceptLoadCivilization;
        break;
    case 51:
    case 119:
        event = new EEUIECBAcceptChangeName;
        break;
    case 105:
    case 118:
        event = new EEUIECBDisplayDeleteCivDialog;
        break;
    }
    return event;
}

// the main form
static UIEvent *FUN_0065af3a(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    switch (id) {
    case 22:
        event = new EEUIEMGDisplayStatistics;
        break;
    case 23:
        event = new EEUIEMGDisplayDiplomacy;
        break;
    case 24:
    case 211:
        event = new EEUIEMGDisplayCivBuilder;
        break;
    case 25:
        event = new EEUIEMGDisplayChat;
        break;
    case 26:
        event = new EEUIEMGDisplayOptions;
        break;
    case 27:
        event = new EEUIELoadUnit;
        break;
    case 122:
    case 212:
        event = new EEUIEMGDisplayScenarioIntro;
        break;
    case 138:
        event = new EEUIEHKUnitSelection(32, true, false);
        break;
    case 139:
        event = new EEUIEHKUnitSelection(0, false, true);
        break;
    case 140:
        event = new EEUIEMGIncrementRallyTimer(1);
        break;
    case 141:
        event = new EEUIEMGIncrementRallyTimer(2);
        break;
    case 142:
        event = new EEUIEMGIncrementRallyTimer(3);
        break;
    case 143:
        event = new EEUIEMGEndScenarioDialog;
        break;
    case 185:
        event = new EEUIEMGToggleShowHiddenUnits;
        break;
    case 204:
        event = new EEUIEMGFlareMode;
        break;
    case 205:
        event = new EEUIEMGUnitBehavior(0);
        break;
    case 206:
        event = new EEUIEMGUnitBehavior(1);
        break;
    case 207:
        event = new EEUIEMGUnitBehavior(2);
        break;
    case 209:
        event = new EEUIEMGUnitBehavior(5);
        break;
    case 241:
        event = new EEUIEFormationChange(0);
        break;
    case 242:
        event = new EEUIEFormationChange(1);
        break;
    case 243:
        event = new EEUIEFormationChange(2);
        break;
    case 244:
        event = new EEUIEFormationChange(3);
        break;
    case 245:
        event = new EEUIEFormationChange(4);
        break;
    case 246:
        event = new EEUIEFormationChange(5);
        break;
    case 247:
        event = new EEUIEFormationChange(6);
        break;
    case 248:
        event = new EEUIEFormationChange(7);
        break;
    case 249:
        event = new EEUIEMGShowPreviousMessages;
        break;
    }
    return event;
}

// the main menu and the editors'
static UIEvent *FUN_0065b496(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    if ((id >= 28 && id <= 33) || (id >= 186 && id <= 240)) {
        switch (id) {
        case 28:
            event = new EEUIEMSESinglePlayer;
            break;
        case 29:
            event = new EEUIEEEEScenarioEditor;
            break;
        case 30:
            event = new EEUIEMSEMultiPlayer;
            break;
        case 31:
            event = new EEUIEMSEExitGame;
            break;
        case 32:
            event = new EEUIEMSEGameSettings;
            break;
        case 33:
            event = new EEUIEMSETestButton;
            break;
        case 186:
            event = new EEUIEEEESubMenuOpen;
            break;
        case 187:
            event = new EEUIEEEEScenarioEditor;
            break;
        case 188:
            event = new EEUIEEEEMainMenu;
            break;
        case 189:
            event = new EEUIEEEEEditor;
            break;
        case 240:
            event = new EEUIEEEECivBuilder;
            break;
        }
    }
    return event;
}

// the campaigns
static UIEvent *FUN_0065b684(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    if (id >= 85 && id <= 93) {
        switch (id) {
        case 85:
            event = new EEUIEPCEBackToSinglePlayer;
            break;
        case 86:
            event = new EEUIEPCECampaign1;
            break;
        case 87:
            event = new EEUIEPCECampaign2;
            break;
        case 88:
            event = new EEUIEPCECampaign3;
            break;
        case 89:
            event = new EEUIEPCECampaign4;
            break;
        case 90:
            event = new EEUIESPELoadGame;
            break;
        case 92:
            event = new EEUIEPCECustomCampaign;
            break;
        case 93:
            event = new EEUIEPCELearningCampaign;
            break;
        }
    }
    return event;
}

// the statistics after a game
static UIEvent *FUN_0065b7da(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    if (id >= 144 && id <= 184) {
        switch (id) {
        case 144:
            event = new EEUIEPGSETabSummary;
            break;
        case 145:
            event = new EEUIEPGSETabTimeLine;
            break;
        case 146:
            event = new EEUIEPGSETabMilitary;
            break;
        case 147:
            event = new EEUIEPGSETabEconomy;
            break;
        case 148:
            event = new EEUIEPGSETabEpoch;
            break;
        case 149:
            event = new EEUIEPGSETabSociety;
            break;
        case 150:
            event = new EEUIEPGSETabMisc;
            break;
        case 151:
            event = new EEUIEPGSEExit;
            break;
        case 152:
        case 153:
        case 154:
        case 155:
        case 156:
        case 157:
        case 158:
        case 159:
        case 160:
        case 161:
        case 162:
        case 163:
        case 164:
        case 165:
        case 166:
        case 167:
            event = new EEUIEPGSEPlayerChecked(id);
            break;
        case 168:
        case 169:
        case 170:
        case 171:
        case 172:
        case 173:
        case 174:
        case 175:
        case 176:
        case 177:
        case 178:
        case 179:
        case 180:
        case 181:
        case 182:
        case 183:
            event = new EEUIEPGSEPlayerUnChecked(id);
            break;
        case 184:
            event = new EEUIEPGSENextGraph;
            break;
        }
    }
    return event;
}

void EEUIManager::FUN_0065b9f5()
{
    if (mUnknown130 == NULL) {
#ifdef PORT
        // it's for 800x600, whatever size the picture has now: with the original's letters
        U32 height = gLook.mHeight;
        gLook.mHeight = 0;
        FollowTextSize();
#endif
        mUnknown130 = new EEUIFScenarioEditor(this);
#ifdef PORT
        gLook.mHeight = height;
        FollowTextSize();
#endif
    }
}

// a scenario's introduction
static UIEvent *FUN_0065ba24(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    if (id >= 94 && id <= 137) {
        switch (id) {
        case 94:
            event = new EEUIESIEBack;
            break;
        case 95:
            event = new EEUIESIEBriefing;
            break;
        case 96:
            event = new EEUIESIEHints;
            break;
        case 97:
            event = new EEUIESIEHistory;
            break;
        case 98:
            event = new EEUIESIEMap;
            break;
        case 99:
            event = new EEUIESIEMovie;
            break;
        case 100:
            event = new EEUIESIEStart;
            break;
        case 124:
        case 126:
        case 128:
        case 130:
        case 132:
        case 134:
        case 136:
            event = new EEUISIEMouseOverButton;
            break;
        case 125:
        case 127:
        case 129:
        case 131:
        case 133:
        case 135:
        case 137:
            event = new EEUISIEMouseOutButton;
            break;
        }
    }
    return event;
}

// loading a scenario of one's own
static UIEvent *FUN_0065bbe6(UIForm *form, U32 id)
{
    UIEvent *event = NULL;

    if (id >= 101 && id <= 104) {
        switch (id) {
        case 101:
        case 102:
            event = new EEUIESCLELoadFile(DAT_00919718, "Scenarios\\", form);
            break;
        case 103:
            event = new EEUIESCLECancel;
            break;
        case 104:
            event = new EEUIESLEDeleteFile(form->GetControl(3));
            break;
        }
    }
    return event;
}

// the single player's menu
static UIEvent *FUN_0065bcbd(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    if (id >= 35 && id <= 40) {
        switch (id) {
        case 35:
            event = new EEUIESPECampaign;
            break;
        case 36:
            event = new EEUIESPECivCampaign;
            break;
        case 37:
            event = new EEUIESPELearningScenarios;
            break;
        case 38:
            event = new EEUIESPELoadGame;
            break;
        case 39:
            event = new EEUIESPEMainMenu;
            break;
        case 40:
            event = new EEUIESPERandomMap;
            break;
        }
    }
    return event;
}

// loading a saved game, from the menu
static UIEvent *FUN_0065bdb8(UIForm *form, U32 id)
{
    UIEvent *event = NULL;

    if (id >= 41 && id <= 44) {
        switch (id) {
        case 44:
            event = new EEUIESLEDeleteFile(form->GetControl(4));
            break;
        case 43:
            event = new EEUIESPLECancel;
            break;
        case 41:
        case 42:
            event = new EEUIESPLELoadFile(DAT_00919728, "Saved Games\\", form);
            break;
        }
    }
    return event;
}

UIForm *EEUIManager::CreateForm(const UIDbDataForms &data)
{
    UIForm *form;

    switch (data.mID) {
    case 11:
        form = new EEUIFMainGame(this, data);
        break;
    default:
        form = UIManager::CreateForm(data);
        break;
    }
    return form;
}

// the types of the game's controls in the database (our names)
enum {
    kControlStatusButton = 1000,                // of the selected units' panel
    kControlMiniMap = 1001,
    kControlErrorLog = 1003,
    kControlAttribute = 1005,
    kControlUnitStatusBar = 1006,
    kControlSelectUnits = 1007,                 // the world, for the left mouse button
    kControlCommandUnits = 1008,                // the same, for the right one
    kControlPortrait = 1009,
    kControlChatLine = 1010,
    kControlCivilizationList = 1011,
    kControlWonNetStatBox = 1013,
    kControlUnitIconBar = 1014,
    kControlSavedGroup = 1015,
    kControlLineGraph = 1016,
    kControlPing = 1017,
    kControlWonNetRoomsBox = 1018,
    kControlWonNetGamesBox = 1019
};

UIControl *EEUIManager::CreateUserDefinedControl(UIControlsTable &table)
{
    std::vector<UWideString> strings;
    GERectangle rectangle;
    GERectangle screen;
    UIForm *form = GetFormByID(table.GetFormID());
    GEWindow *window = GetRasterizer()->GetWindow(GetScreen());
    KEPT excess = form->GetUseExclusiveCoords() ? 0.0f : 1.0f;     // the last pixel is in it, or isn't
    UIControl *control;

    screen.SetLeft(0.0f);
    screen.SetTop(0.0f);
    screen.SetRight(window->GetWidth() - excess);
    screen.SetBottom(window->GetHeight() - excess);
#ifdef PORT
    table.GetLayout().CalculateRectangle(screen, rectangle, form->GetUseExclusiveCoords(), form->mIsAtSides, false);
#else
    table.GetLayout().CalculateRectangle(screen, rectangle, form->GetUseExclusiveCoords());
#endif
    table.SetupStringArray(this, strings);
    switch (table.GetControlType()) {
    case kControlMiniMap:
        control = new EEUIMiniMap(rectangle, form, table.GetFormIndex(), table.GetID(), 0);
        break;
    case kControlStatusButton:
        control = new EEUIFMGStatusButton(this, rectangle, table);
        break;
    case kControlErrorLog:
        control = new EEUIFMGErrorLog(rectangle, form, table.GetFont(), std::vector<UWideString>(), table.GetFormIndex(),
                                      table.GetID());
        break;
    case kControlAttribute:
        control = new EEUIFMGAttribute(table.GetFont(), form, rectangle, table.GetFormIndex(), table.GetID(),
                                       table.GetTextForeground(), false, table.GetBorderThickness());
        break;
    case kControlUnitStatusBar:
        control = new EEUIFMGStatusBar(table.GetFormID(), table.GetFormIndex(), table.GetLayout(), 800, 600, rectangle,
                                       form, false, true);
        break;
    case kControlSelectUnits:
        control = new EEUICSelectUnits(form, table.GetID(), table.GetFormIndex(), mUnknown12c->mClick,
                                       mUnknown12c->mLasso);
        break;
    case kControlCommandUnits:
        control = new EEUICCommandUnits(form, table.GetID(), table.GetFormIndex(), mUnknown12c->mClick);
        break;
    case kControlPortrait:
        control = new EEUICPortrait(form, rectangle, table.GetID(), table.GetFormIndex(), false);
        break;
    case kControlChatLine:
        control = new EEUICChatLine(rectangle, table, form);
        break;
    case kControlCivilizationList:
        table.SetupFont(this, rectangle, true);
        control = new EECBUIListBox(table, table.GetID(), strings, table.GetFont(), rectangle, form,
                                    table.GetFormIndex(), table.GetBorderThickness(), table.GetStartChecked());
        break;
    case kControlWonNetRoomsBox:
        control = new EEUICWonNetRoomsBox(table.GetID(), table.GetFont(), GE2DPoint(rectangle.GetLeft(), rectangle.GetTop()),
                                          (U32)rectangle.GetWidth(), (U32)rectangle.GetHeight(), form,
                                          table.GetFormIndex(), table.GetBorderThickness());
        break;
    case kControlWonNetGamesBox:
        control = new EEUICWonNetGamesBox(table.GetID(), table.GetFont(), GE2DPoint(rectangle.GetTopLeft()),
                                          (U32)rectangle.GetWidth(), (U32)rectangle.GetHeight(), form,
                                          table.GetFormIndex(), table.GetBorderThickness());
        break;
    case kControlWonNetStatBox:
        control = new EEUICWonNetStatBox(table.GetID(), table.GetFont(), GE2DPoint(rectangle.GetTopLeft()),
                                         (U32)rectangle.GetWidth(), (U32)rectangle.GetHeight(), form,
                                         table.GetFormIndex(), table.GetBorderThickness());
        break;
    case kControlSavedGroup:
        control = new EEUIBSavedGroup(table, rectangle, form);
        break;
    case kControlUnitIconBar:
        control = new EEUICUnitIconBar(table, rectangle, form);
        break;
    case kControlLineGraph:
        control = new EEUIPGSLineGraph(table.GetID(), rectangle, form, table.GetFormIndex(), table.GetBorderThickness());
        ((UIGraph *)control)->SetFont(table.GetFont());
        ((UIGraph *)control)->SetFontColor(table.GetTextForeground());
        break;
    case kControlPing:
        control = new EEUICPing(table.GetID(), GE2DPoint(rectangle.GetTopLeft()), form, table.GetFormIndex());
        break;
    default:
        control = NULL;
        break;
    }
    return control;
}

// WON's screens
static UIEvent *FUN_0065c5ee(UIForm *, U32 id)
{
    UIEvent *event = NULL;

    switch (id) {
    case 106:
        event = new EEUIEWNSCancel;
        break;
    }
    return event;
}

UIBackground *EEUIManager::CreateUserDefinedBackground(const UIBackgroundTable &table)
{
    UIBackground *background = NULL;
    GETextureDescription description;

    description.mPixelDepth = GetUITextureBitDepth();
    description.mMipLevelsToDrop = 0;
    description.mVolatility = 1;
    description.mFrameFormat = 0;
    description.mIs3DRenderable = false;
    description.mIsTransparencyEnabled = false;
    description.mCreateMIPMaps = true;
    description.mHasAlpha = table.GetHasAlpha();
    if (table.GetBackgroundType() == kBackgroundGeneric) {
        UIForm *form = GetFormByID(table.GetFormID());

        if (form != NULL) {
            bool hasFrame = table.GetAttribute1();
            bool hasLargeCorners = table.GetAttribute2();
            bool hasSideKnobs = table.GetAttribute3();

            background = new EEUIBGenericBackground(
                table.GetBackgroundID(), table.GetTextureFile(), description, table.GetLayout(), form,
                table.GetDrawPriority(), table.GetColor(), table.GetVisible(), table.GetOpacity(), 1.0f, 1.0f,
                (hasSideKnobs == true ? kBackgroundHasSideKnobs : 0)
                    | (hasLargeCorners == true ? kBackgroundHasLargeCorners : 0)
                    | (hasFrame == true ? kBackgroundHasFrame : 0));
        }
    }
    return background;
}

void EEUIManager::FUN_0065c618()
{
    if (mUnknown130 != NULL) {
        delete mUnknown130;
        mUnknown130 = NULL;
    }
}

#ifdef PORT
bool EEUIManager::HasMessageBox() const
{
    for (U32 i = 0; i < GetFormCount(); i++)
        if (dynamic_cast<EEUIFError *>(GetFormOfStack(i)) != NULL)
            return true;
    return false;
}
#endif

void EEUIManager::FUN_0065c634(const UWideString &text, S32 alignment, void (*callback)(const char *), bool isPassword)
{
    EEUIFError *form = new EEUIFError(this);

    form->FUN_0064afd6(text, alignment, callback, isPassword);
}

void EEUIManager::FUN_0065c66d(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), UIForm *form)
{
    EEUIFError *error = new EEUIFError(this);

    error->FUN_0064b13b(text, alignment, argument, callback, form);
}

void EEUIManager::FUN_0065c6a9(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), bool isShown)
{
    EEUIFError *form = new EEUIFError(this);

    form->FUN_0064b244(text, alignment, argument, callback, isShown);
}

void EEUIManager::FUN_0065c6e5(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), void (*other)(UPTR))
{
    EEUIFError *form = new EEUIFError(this);

    form->FUN_0064b350(text, alignment, argument, callback, other);
}

void EEUIManager::FUN_0065c721(const UWideString &text, S32 alignment, UPTR argument, void (*callback)(UPTR), void (*other)(UPTR))
{
    EEUIFError *form = new EEUIFError(this);

    form->FUN_0064b4b5(text, alignment, argument, callback, other);
}

void EEUIManager::FUN_0065c75d()
{
    UWideString ownName;
    UWideString name;
    EEPlayerOptions own;
    EEPlayerOptions computer;

    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteLock();
    mUnknown13c = true;
    DAT_00917588.mOptions.mField_408 = false;
    delete DAT_0091984c;
    DAT_0091984c = new EEServer(UWideString("EEName"), DAT_00918ea8.GetNetworkAdapter(), 0, 0, true, true);
    ((EEServer *)DAT_0091984c)->StartThreads();
    ((EEServer *)DAT_0091984c)->mNumStartLoadingResponses = 0;
    EEWorld::DAT_00918300.mUnknown51c.mMapSize = 1;
    EEWorld::DAT_00918300.mUnknown51c.mGameType = 3;
    EEWorld::DAT_00918300.mUnknown51c.mStartingEpoch = 0;
    EEWorld::DAT_00918300.mUnknown51c.mGameVariant = 0;
    gResource->GetString(kStringEditorPlayer, ownName);
    own.mColor = 0;
    own.mField_34 = true;
    own.mName = ownName;
    own.mPlayer = 0;
    own.mIsReady = true;
    own.mType = kPlayerTypeHuman;
    own.mCivilization = DAT_00917bb0.GetField_10(kWorldEditorCivilization);
    EEWorld::DAT_00918300.mUnknown51c.mPlayers[0] = own;
    SPEND(4, EEWorld::DAT_00918300.mUnknown9c0.size());
    gResource->GetString(kStringEditorComputer, name);
    computer.mField_34 = false;
    computer.mName = name;
    computer.mType = kPlayerTypeComputer;
    computer.mIsReady = true;
    EEPlayerOptions *player = &EEWorld::DAT_00918300.mUnknown51c.mPlayers[1];
    for (U32 i = 1; i < kNumPlayerOptions; i++, player++) {
        computer.mPlayer = i;
        computer.mColor = i;
        computer.mCivilization = DAT_00917bb0.GetField_10(kWorldEditorCivilization);
        *player = computer;
    }
    ((EEServer *)DAT_0091984c)->StopPing();
    ((EEServer *)DAT_0091984c)->mLoadingState = 1;
    DAT_0091984c->ProcessLocalUserInput(new EEMStartLoading(1, TMGetTime()), kNESlotAll);
    EEWorld::DAT_00918300.mUnknown51c.mLock->WriteUnlock();
}

S32 EEUIManager::UpdateKeyboard()
{
    UWideString unused;
    ISEntity *entity;
    bool isPressed = false;

    gISKeyboard->GetEntity(0x01, entity);           // Escape
    if (entity->JustPressed())
        isPressed = true;
    gISKeyboard->GetEntity(0x1c, entity);           // Return
    if (entity->JustPressed())
        isPressed = true;
    gISKeyboard->GetEntity(0x39, entity);           // space
    if (entity->JustPressed())
        isPressed = true;
    if (isPressed && gGraphicsThread->mIsMovieShown) {
        gGraphicsThread->FUN_00510510();
        while (gGraphicsThread->mIsMovieShown)
            Sleep(1);
    }
    if (GetCurrentForm() != NULL && !GetCurrentForm()->GetIsKeyboardCaptured() && !EEWorld::DAT_00918300.mUnknownb98) {
        gISKeyboard->GetEntity(0x43, entity);       // F9
        if (entity->JustPressed()) {
            FUN_006632e9();
            return keseOK;
        }
    }
    return UIManager::UpdateKeyboard();
}

S32 EEUIManager::UpdateMouse(const GE2DPoint &location)
{
    if (GetLMouseButton()->JustPressed() || GetRMouseButton()->JustPressed()) {
        bool isShown = gGraphicsThread->mIsMovieShown;

        if (isShown) {
            gGraphicsThread->FUN_00510510();
            while (gGraphicsThread->mIsMovieShown)
                Sleep(1);
        }
    }
    return UIManager::UpdateMouse(location);
}

S32 EEUIELoadUnit::ProcessEvent(UIForm *form, UIEntity *)
{
    ((EEUIFMainGame *)form)->mUnknown4e8->FUN_0064c74d();
    return 0;
}

S32 EEUIECancel::ProcessEvent(UIForm *, UIEntity *)
{
    return gUserInterfaceThread->FUN_00661e5d(mForm);
}

bool FUN_00651420()
{
    return false;
}

void EEUIManager::FUN_005248d4()
{
}
