// The events of the forms' and their controls' that the interface's database names by a number:
// EEUIManager makes them (EEUIManager.cpp). All from RTTI. Their code is in several files, WON's in EEUIEWonNetEvents.cpp.
// Those of a game itself are in EEUIEMainGameEvents.h.
#ifndef EE_EEUIEVENTS_H
#define EE_EEUIEVENTS_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"
#include "../lle/UString.h"

class UIControl;
class UIForm;

// --- the game's settings -------------------------------------------------------------

class EEUIEGSEMusicVolumeSlider : public UIEvent {
public:
    virtual ~EEUIEGSEMusicVolumeSlider() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEMusicVolumeSlider, 0xc);

class EEUIEGSECancel : public UIEvent {
public:
    virtual ~EEUIEGSECancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSECancel, 0xc);

class EEUIEGSERestoreDefault : public UIEvent {
public:
    virtual ~EEUIEGSERestoreDefault() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSERestoreDefault, 0xc);

class EEUIEGSEVideoTab : public UIEvent {
public:
    virtual ~EEUIEGSEVideoTab() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEVideoTab, 0xc);

class EEUIEGSEAudioTab : public UIEvent {
public:
    virtual ~EEUIEGSEAudioTab() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEAudioTab, 0xc);

class EEUIEGSEInterfaceTab : public UIEvent {
public:
    virtual ~EEUIEGSEInterfaceTab() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEInterfaceTab, 0xc);

class EEUIEGSEVideoCardComboBox : public UIEvent {
public:
    virtual ~EEUIEGSEVideoCardComboBox() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEVideoCardComboBox, 0xc);

class EEUIEGSERenderingSystemListBox : public UIEvent {
public:
    virtual ~EEUIEGSERenderingSystemListBox() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSERenderingSystemListBox, 0xc);

class EEUIEGSESoundVolumeSlider : public UIEvent {
public:
    virtual ~EEUIEGSESoundVolumeSlider() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSESoundVolumeSlider, 0xc);

class EEUIEGSEMusicQualityRadio : public UIEvent {
public:
    virtual ~EEUIEGSEMusicQualityRadio() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEMusicQualityRadio, 0xc);

class EEUIEGSETestSoundVolume : public UIEvent {
public:
    virtual ~EEUIEGSETestSoundVolume() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSETestSoundVolume, 0xc);

class EEUIEGSEGraphicsQuality : public UIEvent {
public:
    virtual ~EEUIEGSEGraphicsQuality() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEGraphicsQuality, 0xc);

class EEUIEGSEAdvancedGraphicsSettingsChanged : public UIEvent {
public:
    virtual ~EEUIEGSEAdvancedGraphicsSettingsChanged() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEAdvancedGraphicsSettingsChanged, 0xc);

// --- the main menu -------------------------------------------------------------------

class EEUIEMSEOpen : public UIEvent {
public:
    virtual ~EEUIEMSEOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSEOpen, 0xc);

class EEUIEMSETestButton : public UIEvent {
public:
    virtual ~EEUIEMSETestButton() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIEMSETestButton, 0xc);

class EEUIEMSESinglePlayer : public UIEvent {
public:
    virtual ~EEUIEMSESinglePlayer() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSESinglePlayer, 0xc);

class EEUIEMSEMultiPlayer : public UIEvent {
public:
    virtual ~EEUIEMSEMultiPlayer() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSEMultiPlayer, 0xc);

class EEUIEMSEExitGame : public UIEvent {
public:
    virtual ~EEUIEMSEExitGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSEExitGame, 0xc);

class EEUIEMSEGameSettings : public UIEvent {
public:
    virtual ~EEUIEMSEGameSettings() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSEGameSettings, 0xc);

// --- the chat log --------------------------------------------------------------------

class EEUIECLEOpenChatLog : public UIEvent {
public:
    virtual ~EEUIECLEOpenChatLog() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECLEOpenChatLog, 0xc);

class EEUIECLEMousePressed : public UIEvent {
public:
    virtual ~EEUIECLEMousePressed() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECLEMousePressed, 0xc);

class EEUIECLECloseChatLog : public UIEvent {
public:
    virtual ~EEUIECLECloseChatLog() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECLECloseChatLog, 0xc);

// --- the chat and the campaign editor ------------------------------------------------

class EEUIECEOpenChat : public UIEvent {
public:
    virtual ~EEUIECEOpenChat() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEOpenChat, 0xc);

class EEUIECECloseChat : public UIEvent {
public:
    virtual ~EEUIECECloseChat() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECECloseChat, 0xc);

class EEUIECECancel : public UIEvent {
public:
    virtual ~EEUIECECancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECECancel, 0xc);

class EEUIECEChangeSendMessageType : public UIEvent {
public:
    EEUIECEChangeSendMessageType(S32 chatType) { mChatType = chatType; }
    virtual ~EEUIECEChangeSendMessageType() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    S32 mChatType;                              // c who gets it, EEPlayer's mUnknown9e0
};

ASSERT_SIZE(EEUIECEChangeSendMessageType, 0x10);

class EEUIECEChangeUserChatType : public UIEvent {
public:
    EEUIECEChangeUserChatType(bool isBackwards) { mIsBackwards = isBackwards; }
    virtual ~EEUIECEChangeUserChatType() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    bool mIsBackwards;                          // c
};

ASSERT_SIZE(EEUIECEChangeUserChatType, 0x10);

class EEUIECEChatKeyboardFocus : public UIEvent {
public:
    virtual ~EEUIECEChatKeyboardFocus() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEChatKeyboardFocus, 0xc);

class EEUIECEEscape : public UIEvent {
public:
    virtual ~EEUIECEEscape() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEEscape, 0xc);

class EEUIECESendMessage : public UIEvent {
public:
    virtual ~EEUIECESendMessage() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECESendMessage, 0xc);

class EEUIECEOpen : public UIEvent {
public:
    virtual ~EEUIECEOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEOpen, 0xc);

class EEUIECEClose : public UIEvent {
public:
    virtual ~EEUIECEClose() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIECEClose, 0xc);

class EEUIECEAddScenario : public UIEvent {
public:
    virtual ~EEUIECEAddScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEAddScenario, 0xc);

class EEUIECECampaignDelete : public UIEvent {
public:
    virtual ~EEUIECECampaignDelete() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECECampaignDelete, 0xc);

class EEUIECECampaignNameChanged : public UIEvent {
public:
    virtual ~EEUIECECampaignNameChanged() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIECECampaignNameChanged, 0xc);

class EEUIECECampaignSave : public UIEvent {
public:
    virtual ~EEUIECECampaignSave() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECECampaignSave, 0xc);

class EEUIECECampaignSelected : public UIEvent {
public:
    virtual ~EEUIECECampaignSelected() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECECampaignSelected, 0xc);

class EEUIECEMoveScenarioUp : public UIEvent {
public:
    virtual ~EEUIECEMoveScenarioUp() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEMoveScenarioUp, 0xc);

class EEUIECEMoveScenarioDown : public UIEvent {
public:
    virtual ~EEUIECEMoveScenarioDown() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEMoveScenarioDown, 0xc);

class EEUIECERemoveScenario : public UIEvent {
public:
    virtual ~EEUIECERemoveScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECERemoveScenario, 0xc);

class EEUIECEMainScreen : public UIEvent {
public:
    virtual ~EEUIECEMainScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEMainScreen, 0xc);

class EEUIECEScenarioEditorOpen : public UIEvent {
public:
    virtual ~EEUIECEScenarioEditorOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEScenarioEditorOpen, 0xc);

class EEUIECEPasswordEntered : public UIEvent {
public:
    virtual ~EEUIECEPasswordEntered() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECEPasswordEntered, 0xc);

class EEUIECECampaignNew : public UIEvent {
public:
    virtual ~EEUIECECampaignNew() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECECampaignNew, 0xc);

// --- a scenario's introduction -------------------------------------------------------

class EEUIESIEOpen : public UIEvent {
public:
    virtual ~EEUIESIEOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEOpen, 0xc);

class EEUIESIEClose : public UIEvent {
public:
    virtual ~EEUIESIEClose() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEClose, 0xc);

class EEUIESIEBack : public UIEvent {
public:
    virtual ~EEUIESIEBack() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEBack, 0xc);

class EEUIESIEBriefing : public UIEvent {
public:
    virtual ~EEUIESIEBriefing() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEBriefing, 0xc);

class EEUIESIEHints : public UIEvent {
public:
    virtual ~EEUIESIEHints() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEHints, 0xc);

class EEUIESIEHistory : public UIEvent {
public:
    virtual ~EEUIESIEHistory() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEHistory, 0xc);

class EEUIESIEMap : public UIEvent {
public:
    virtual ~EEUIESIEMap() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEMap, 0xc);

class EEUIESIEMovie : public UIEvent {
public:
    virtual ~EEUIESIEMovie() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEMovie, 0xc);

class EEUIESIEStart : public UIEvent {
public:
    virtual ~EEUIESIEStart() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIEStart, 0xc);

// --- a scenario's introduction, as well ----------------------------------------------

class EEUISIEMouseOverButton : public UIEvent {
public:
    virtual ~EEUISIEMouseOverButton() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUISIEMouseOverButton, 0xc);

class EEUISIEMouseOutButton : public UIEvent {
public:
    virtual ~EEUISIEMouseOutButton() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUISIEMouseOutButton, 0xc);

// --- WON's screens -------------------------------------------------------------------

class EEUIEWNSOpen : public UIEvent {
public:
    virtual ~EEUIEWNSOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNSOpen, 0xc);

class EEUIEWNSCancel : public UIEvent {
public:
    virtual ~EEUIEWNSCancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNSCancel, 0xc);

// --- a form that no other event is for -----------------------------------------------

class EEUIESSEOpen : public UIEvent {
public:
    virtual ~EEUIESSEOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESSEOpen, 0xc);

// --- loading a saved game, from the menu ---------------------------------------------

class EEUIESPLEOpen : public UIEvent {
public:
    virtual ~EEUIESPLEOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESPLEOpen, 0xc);

class EEUIESPLELoadFile : public UIEvent {
public:
    EEUIESPLELoadFile(const UString &extension, const UString &directory, UIForm *form)
        : mExtension(extension), mDirectory(directory), mForm(form) {}
    virtual ~EEUIESPLELoadFile() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UString mExtension;     // c  (these three: our names)
    UString mDirectory;     // 1c
    UIForm *mForm;          // 2c shown when it is done
};

ASSERT_SIZE(EEUIESPLELoadFile, 0x30);

class EEUIESPLECancel : public UIEvent {
public:
    virtual ~EEUIESPLECancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESPLECancel, 0xc);

// --- the single player's menu --------------------------------------------------------

class EEUIESPELoadGame : public UIEvent {
public:
    virtual ~EEUIESPELoadGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESPELoadGame, 0xc);

class EEUIESPECampaign : public UIEvent {
public:
    virtual ~EEUIESPECampaign() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESPECampaign, 0xc);

class EEUIESPECivCampaign : public UIEvent {
public:
    virtual ~EEUIESPECivCampaign() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESPECivCampaign, 0xc);

class EEUIESPELearningScenarios : public UIEvent {
public:
    virtual ~EEUIESPELearningScenarios() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIESPELearningScenarios, 0xc);

class EEUIESPEMainMenu : public UIEvent {
public:
    virtual ~EEUIESPEMainMenu() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESPEMainMenu, 0xc);

class EEUIESPERandomMap : public UIEvent {
public:
    virtual ~EEUIESPERandomMap() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESPERandomMap, 0xc);

// --- loading a scenario of one's own -------------------------------------------------

class EEUIESCLEOpen : public UIEvent {
public:
    virtual ~EEUIESCLEOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESCLEOpen, 0xc);

class EEUIESCLELoadFile : public UIEvent {
public:
    EEUIESCLELoadFile(const UString &extension, const UString &directory, UIForm *form)
        : mExtension(extension), mDirectory(directory), mForm(form) {}
    virtual ~EEUIESCLELoadFile() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UString mExtension;     // c  (these three: our names)
    UString mDirectory;     // 1c
    UIForm *mForm;          // 2c shown when it is done
};

ASSERT_SIZE(EEUIESCLELoadFile, 0x30);

class EEUIESCLECancel : public UIEvent {
public:
    virtual ~EEUIESCLECancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESCLECancel, 0xc);

// --- the campaigns -------------------------------------------------------------------

class EEUIEPCEBackToSinglePlayer : public UIEvent {
public:
    virtual ~EEUIEPCEBackToSinglePlayer() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCEBackToSinglePlayer, 0xc);

class EEUIEPCECampaign1 : public UIEvent {
public:
    virtual ~EEUIEPCECampaign1() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCECampaign1, 0xc);

class EEUIEPCECampaign2 : public UIEvent {
public:
    virtual ~EEUIEPCECampaign2() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCECampaign2, 0xc);

class EEUIEPCECampaign3 : public UIEvent {
public:
    virtual ~EEUIEPCECampaign3() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCECampaign3, 0xc);

class EEUIEPCECampaign4 : public UIEvent {
public:
    virtual ~EEUIEPCECampaign4() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCECampaign4, 0xc);

class EEUIEPCECustomCampaign : public UIEvent {
public:
    virtual ~EEUIEPCECustomCampaign() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCECustomCampaign, 0xc);

class EEUIEPCELearningCampaign : public UIEvent {
public:
    virtual ~EEUIEPCELearningCampaign() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCELearningCampaign, 0xc);

// --- the statistics after a game -----------------------------------------------------

class EEUIEPGSEOpen : public UIEvent {
public:
    virtual ~EEUIEPGSEOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSEOpen, 0xc);

class EEUIEPGSEClose : public UIEvent {
public:
    virtual ~EEUIEPGSEClose() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSEClose, 0xc);

class EEUIEPGSETabSummary : public UIEvent {
public:
    virtual ~EEUIEPGSETabSummary() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSETabSummary, 0xc);

class EEUIEPGSETabTimeLine : public UIEvent {
public:
    virtual ~EEUIEPGSETabTimeLine() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSETabTimeLine, 0xc);

class EEUIEPGSETabMilitary : public UIEvent {
public:
    virtual ~EEUIEPGSETabMilitary() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSETabMilitary, 0xc);

class EEUIEPGSETabEconomy : public UIEvent {
public:
    virtual ~EEUIEPGSETabEconomy() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSETabEconomy, 0xc);

class EEUIEPGSETabEpoch : public UIEvent {
public:
    virtual ~EEUIEPGSETabEpoch() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSETabEpoch, 0xc);

class EEUIEPGSETabSociety : public UIEvent {
public:
    virtual ~EEUIEPGSETabSociety() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSETabSociety, 0xc);

class EEUIEPGSETabMisc : public UIEvent {
public:
    virtual ~EEUIEPGSETabMisc() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSETabMisc, 0xc);

class EEUIEPGSEExit : public UIEvent {
public:
    virtual ~EEUIEPGSEExit() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSEExit, 0xc);

class EEUIEPGSEPlayerChecked : public UIEvent {
public:
    EEUIEPGSEPlayerChecked(U32 event) : mEvent(event) {}
    virtual ~EEUIEPGSEPlayerChecked() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mEvent;         // c  its number in the database (our name)
};

ASSERT_SIZE(EEUIEPGSEPlayerChecked, 0x10);

class EEUIEPGSEPlayerUnChecked : public UIEvent {
public:
    EEUIEPGSEPlayerUnChecked(U32 event) : mEvent(event) {}
    virtual ~EEUIEPGSEPlayerUnChecked() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mEvent;         // c  (our name)
};

ASSERT_SIZE(EEUIEPGSEPlayerUnChecked, 0x10);

class EEUIEPGSENextGraph : public UIEvent {
public:
    virtual ~EEUIEPGSENextGraph() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPGSENextGraph, 0xc);

// --- the diplomacy -------------------------------------------------------------------

class EEUIEDSOpen : public UIEvent {
public:
    virtual ~EEUIEDSOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEDSOpen, 0xc);

class EEUIEDSCustomChatCheckBox : public UIEvent {
public:
    virtual ~EEUIEDSCustomChatCheckBox() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIEDSCustomChatCheckBox, 0xc);

class EEUIEDSAlliedCheckBox : public UIEvent {
public:
    virtual ~EEUIEDSAlliedCheckBox() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIEDSAlliedCheckBox, 0xc);

class EEUIEDSTributeLClick : public UIEvent {
public:
    virtual ~EEUIEDSTributeLClick() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEDSTributeLClick, 0xc);

class EEUIEDSTributeRClick : public UIEvent {
public:
    virtual ~EEUIEDSTributeRClick() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEDSTributeRClick, 0xc);

class EEUIEDSOKButton : public UIEvent {
public:
    virtual ~EEUIEDSOKButton() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEDSOKButton, 0xc);

class EEUIEDSClearTribute : public UIEvent {
public:
    virtual ~EEUIEDSClearTribute() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEDSClearTribute, 0xc);

class EEUIEDSCancel : public UIEvent {
public:
    virtual ~EEUIEDSCancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEDSCancel, 0xc);

// --- the predefined civilizations ----------------------------------------------------

class EEUIEPDCSCancel : public UIEvent {
public:
    virtual ~EEUIEPDCSCancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPDCSCancel, 0xc);

class EEUIEPDCSOk : public UIEvent {
public:
    virtual ~EEUIEPDCSOk() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPDCSOk, 0xc);

class EEUIEPDCSSelectCiv : public UIEvent {
public:
    virtual ~EEUIEPDCSSelectCiv() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPDCSSelectCiv, 0xc);

class EEUIEPDCSClearCivStats : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPDCSClearCivStats, 0xc);

class EEUIEPDCSLoadCiv : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UString mFile;                              // c
};

ASSERT_SIZE(EEUIEPDCSLoadCiv, 0x1c);

// --- saving and loading --------------------------------------------------------------

class EEUIESLEActivateForm : public UIEvent {
public:
    virtual ~EEUIESLEActivateForm() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESLEActivateForm, 0xc);

class EEUIESLEDeleteFile : public UIEvent {
public:
    EEUIESLEDeleteFile(UIControl *list) : mList(list) {}
    virtual ~EEUIESLEDeleteFile() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UIControl *mList;   // c  of the files (our name)
};

ASSERT_SIZE(EEUIESLEDeleteFile, 0x10);

class EEUIESLELoadFile : public UIEvent {
public:
    EEUIESLELoadFile(const UString &extension, const UString &directory, UIForm *form)
        : mExtension(extension), mDirectory(directory), mForm(form) {}
    virtual ~EEUIESLELoadFile() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UString mExtension;     // c  (these three: our names)
    UString mDirectory;     // 1c
    UIForm *mForm;          // 2c shown when it is done
};

ASSERT_SIZE(EEUIESLELoadFile, 0x30);

class EEUIESLESaveFile : public UIEvent {
public:
    EEUIESLESaveFile(const UString &extension, const UString &directory, UIForm *form)
        : mExtension(extension), mDirectory(directory), mForm(form) {}
    virtual ~EEUIESLESaveFile() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UString mExtension;     // c  (these three: our names)
    UString mDirectory;     // 1c
    UIForm *mForm;          // 2c shown when it is done
};

ASSERT_SIZE(EEUIESLESaveFile, 0x30);

class EEUIESLECancelSave : public UIEvent {
public:
    virtual ~EEUIESLECancelSave() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESLECancelSave, 0xc);

class EEUIESLDisplayNewFile : public UIEvent {
public:
    virtual ~EEUIESLDisplayNewFile() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESLDisplayNewFile, 0xc);

// --- the same ------------------------------------------------------------------------

class EEUIECancel : public UIEvent {
public:
    EEUIECancel(UIForm *form) : mForm(form) {}
    virtual ~EEUIECancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UIForm *mForm;      // c  that is shown then (our name)
};

ASSERT_SIZE(EEUIECancel, 0x10);

// --- the civilization builder --------------------------------------------------------

class EEUIECBSaveNameSelected : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBSaveNameSelected, 0xc);

class EEUIECBAcceptLoadCivilization : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBAcceptLoadCivilization, 0xc);

class EEUIECBAcceptSaveCivilization : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBAcceptSaveCivilization, 0xc);

class EEUIECBPurchasedUpgradeSelected : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBPurchasedUpgradeSelected, 0xc);

class EEUIECBPotentialUpgradeSelected : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBPotentialUpgradeSelected, 0xc);

class EEUIECBUpgradePurchaseAttempt : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBUpgradePurchaseAttempt, 0xc);

class EEUIECBUpgradeReturned : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBUpgradeReturned, 0xc);

class EEUIECBUpdateControls : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIECBUpdateControls, 0xc);

class EEUIECBAcceptChanges : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBAcceptChanges, 0xc);

class EEUIECBCancelChanges : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBCancelChanges, 0xc);

class EEUIECBCancelChangeName : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBCancelChangeName, 0xc);

class EEUIECBShowSaveCivDialog : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBShowSaveCivDialog, 0xc);

class EEUIECBCancelSaveCivDialog : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBCancelSaveCivDialog, 0xc);

class EEUIECBShowLoadCivDialog : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBShowLoadCivDialog, 0xc);

class EEUIECBCancelLoadCivDialog : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBCancelLoadCivDialog, 0xc);

class EEUIECBAcceptChangeName : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBAcceptChangeName, 0xc);

class EEUIECBShowChangeNameDialog : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBShowChangeNameDialog, 0xc);

class EEUIECBDisplayDeleteCivDialog : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBDisplayDeleteCivDialog, 0xc);

// --- the editors' menu ---------------------------------------------------------------

class EEUIEEEESubMenuOpen : public UIEvent {
public:
    virtual ~EEUIEEEESubMenuOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEEEESubMenuOpen, 0xc);

class EEUIEEEEScenarioEditor : public UIEvent {
public:
    virtual ~EEUIEEEEScenarioEditor() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEEEEScenarioEditor, 0xc);

class EEUIEEEEMainMenu : public UIEvent {
public:
    virtual ~EEUIEEEEMainMenu() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEEEEMainMenu, 0xc);

class EEUIEEEEEditor : public UIEvent {
public:
    virtual ~EEUIEEEEEditor() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEEEEEditor, 0xc);

class EEUIEEEECivBuilder : public UIEvent {
public:
    virtual ~EEUIEEEECivBuilder() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEEEECivBuilder, 0xc);

// --- the panel for testing sounds ----------------------------------------------------

class EEDSUIAdjustCommandSoundOne : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustCommandSoundOne, 0xc);

class EEDSUIAdjustCommandSoundTwo : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustCommandSoundTwo, 0xc);

class EEDSUIAdjustCreatedSound : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustCreatedSound, 0xc);

class EEDSUIAdjustDyingSound : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustDyingSound, 0xc);

class EEDSUIAdjustSelectedSoundOne : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustSelectedSoundOne, 0xc);

class EEDSUIAdjustSelectedSoundTwo : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustSelectedSoundTwo, 0xc);

class EEDSUIAdjustAttackSoundOne : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustAttackSoundOne, 0xc);

class EEDSUIAdjustAttackSoundTwo : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustAttackSoundTwo, 0xc);

class EEDSUIAdjustWalkSoundOne : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustWalkSoundOne, 0xc);

class EEDSUIAdjustWalkSoundTwo : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIAdjustWalkSoundTwo, 0xc);

class EEDSUIHideDebugSoundPanel : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEDSUIHideDebugSoundPanel, 0xc);

// the form that the list of scenarios goes back to, NULL for the one below it; set by those who open it
extern UIForm *DAT_00941394;

// --- opened by the menus --------------------------------------------------------------

class EEUIEGSEOutOfGameOpen : public UIEvent {
public:
    virtual ~EEUIEGSEOutOfGameOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEOutOfGameOpen, 0xc);

class EEUIESPEOpen : public UIEvent {
public:
    virtual ~EEUIESPEOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESPEOpen, 0xc);

class EEUIEMSOpenMultiplayerScreen : public UIEvent {
public:
    virtual ~EEUIEMSOpenMultiplayerScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSOpenMultiplayerScreen, 0xc);

class EEUIESIESoundOver : public UIEvent {          // the introduction's film has ended
public:
    virtual ~EEUIESIESoundOver() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESIESoundOver, 0xc);

class EEUIEPCEFormOpen : public UIEvent {
public:
    virtual ~EEUIEPCEFormOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCEFormOpen, 0xc);

class EEUIELEActivateSinglePlayer : public UIEvent {
public:
    virtual ~EEUIELEActivateSinglePlayer() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEActivateSinglePlayer, 0xc);

class EEUIESCLLoadScreen : public UIEvent {            // fills the list of scenarios
public:
    EEUIESCLLoadScreen(const UString &extension, const UString &directory)
        : mExtension(extension), mDirectory(directory) {}
    virtual ~EEUIESCLLoadScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UString mExtension;     // c  (these two: our names)
    UString mDirectory;     // 1c
};

ASSERT_SIZE(EEUIESCLLoadScreen, 0x2c);

class EEUIESPLLoadScreen : public UIEvent {            // fills the list of saved games
public:
    EEUIESPLLoadScreen(const UString &extension, const UString &directory)
        : mExtension(extension), mDirectory(directory) {}
    virtual ~EEUIESPLLoadScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UString mExtension;     // c  (these two: our names)
    UString mDirectory;     // 1c
};

ASSERT_SIZE(EEUIESPLLoadScreen, 0x2c);

class EEUIEMGDumpLoadedMedia : public UIEvent {     // the developers'
public:
    EEUIEMGDumpLoadedMedia(bool unknownc, bool unknownd) : mUnknownc(unknownc), mUnknownd(unknownd) {}
    virtual ~EEUIEMGDumpLoadedMedia() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    bool mUnknownc;         // c
    bool mUnknownd;         // d
};

ASSERT_SIZE(EEUIEMGDumpLoadedMedia, 0x10);

class EEUIEMGOEOpenOptionsScreen : public UIEvent {            // the options in a game
public:
    virtual ~EEUIEMGOEOpenOptionsScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEOpenOptionsScreen, 0xc);

class EEUIEMGOECloseOptions : public UIEvent {
public:
    virtual ~EEUIEMGOECloseOptions() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIEMGOECloseOptions, 0xc);

class EEUIEMGOEReturnToGame : public UIEvent {
public:
    virtual ~EEUIEMGOEReturnToGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEReturnToGame, 0xc);

class EEUIEMGOEResign : public UIEvent {
public:
    virtual ~EEUIEMGOEResign() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEResign, 0xc);

class EEUIEMGOEPauseGame : public UIEvent {
public:
    virtual ~EEUIEMGOEPauseGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEPauseGame, 0xc);

class EEUIEMGOEPreviousMessages : public UIEvent {
public:
    virtual ~EEUIEMGOEPreviousMessages() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEPreviousMessages, 0xc);

class EEUIEMGOEGameBriefing : public UIEvent {
public:
    virtual ~EEUIEMGOEGameBriefing() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEGameBriefing, 0xc);

class EEUIEMGOEGameSettings : public UIEvent {
public:
    virtual ~EEUIEMGOEGameSettings() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEGameSettings, 0xc);

class EEUIEMGOESaveGame : public UIEvent {
public:
    virtual ~EEUIEMGOESaveGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOESaveGame, 0xc);

class EEUIEMGOELoadSavedGame : public UIEvent {
public:
    virtual ~EEUIEMGOELoadSavedGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOELoadSavedGame, 0xc);

class EEUIEMGOELoadScenario : public UIEvent {
public:
    EEUIEMGOELoadScenario() : mIsAgain(false) {}
    virtual ~EEUIEMGOELoadScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    bool mIsAgain;          // c  it's the second time, in another turn of the interface's loop (our name)
};

ASSERT_SIZE(EEUIEMGOELoadScenario, 0x10);

class EEUIEMGOERestartGame : public UIEvent {
public:
    virtual ~EEUIEMGOERestartGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOERestartGame, 0xc);

class EEUIEMGOEReturnToEditor : public UIEvent {
public:
    virtual ~EEUIEMGOEReturnToEditor() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEReturnToEditor, 0xc);

class EEUIEMGOEExitGame : public UIEvent {
public:
    virtual ~EEUIEMGOEExitGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGOEExitGame, 0xc);

class EEUIEGSEInGameOpen : public UIEvent {
public:
    virtual ~EEUIEGSEInGameOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEInGameOpen, 0xc);

class EEUIEPCEMouseOver : public UIEvent {            // which campaign it is
public:
    virtual ~EEUIEPCEMouseOver() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPCEMouseOver, 0xc);

class EEUIECSSEFormOpen : public UIEvent {
public:
    virtual ~EEUIECSSEFormOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECSSEFormOpen, 0xc);

class EEUIECSSEFormClose : public UIEvent {
public:
    virtual ~EEUIECSSEFormClose() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIECSSEFormClose, 0xc);

class EEUIECSSESelectCampaign : public UIEvent {
public:
    virtual ~EEUIECSSESelectCampaign() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECSSESelectCampaign, 0xc);

class EEUIECSSESelectScenario : public UIEvent {
public:
    virtual ~EEUIECSSESelectScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECSSESelectScenario, 0xc);

class EEUIECSSESelectDifficultyLevel : public UIEvent {
public:
    virtual ~EEUIECSSESelectDifficultyLevel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECSSESelectDifficultyLevel, 0xc);

class EEUIECSSEStartScenario : public UIEvent {
public:
    virtual ~EEUIECSSEStartScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECSSEStartScenario, 0xc);

class EEUIECSSEBack : public UIEvent {
public:
    virtual ~EEUIECSSEBack() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECSSEBack, 0xc);

class EEUIECCCEFormOpen : public UIEvent {
public:
    virtual ~EEUIECCCEFormOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECCCEFormOpen, 0xc);

class EEUIECCCEFormClose : public UIEvent {
public:
    virtual ~EEUIECCCEFormClose() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIECCCEFormClose, 0xc);

class EEUIECCCESelectCampaign : public UIEvent {
public:
    virtual ~EEUIECCCESelectCampaign() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECCCESelectCampaign, 0xc);

class EEUIECCCEOk : public UIEvent {
public:
    virtual ~EEUIECCCEOk() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECCCEOk, 0xc);

class EEUIECCCECancel : public UIEvent {
public:
    virtual ~EEUIECCCECancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECCCECancel, 0xc);

#endif
