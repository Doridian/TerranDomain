// The events of the form where a game is set up, for one player or several, and what others call of it. All from RTTI.
// Those that the interface's database names by a number are in EEUIEvents.h.
#ifndef EE_EEUIEGAMESETUPEVENTS_H
#define EE_EEUIEGAMESETUPEVENTS_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"
#include "../lle/UWideString.h"

void FUN_005cd07d(U32 player, U32 option);              // shows a player's setting again, an EEPlayerOption or 7 for all
void FUN_005ce1ec();                                    // shows the game's settings again
void FUN_005cacb8();                                    // from here on the controls can be used
void FUN_005ce384(const unsigned char &slot, const unsigned char &percent);     // how much of a file a player has

// --- choosing a saved game or a scenario -----------------------------------------------

class EEUIELECancelLoad : public UIEvent {
public:
    EEUIELECancelLoad() {}
    virtual ~EEUIELECancelLoad() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mGameType;                      // c the one it was before (our name)
};

ASSERT_SIZE(EEUIELECancelLoad, 0x10);

class EEUIELEOpenLoadSavedGame : public UIEvent {
public:
    virtual ~EEUIELEOpenLoadSavedGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEOpenLoadSavedGame, 0xc);

class EEUIELEOpenLoadScenarioGame : public UIEvent {
public:
    virtual ~EEUIELEOpenLoadScenarioGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEOpenLoadScenarioGame, 0xc);

class EEUIELELoadSavedGame : public UIEvent {
public:
    virtual ~EEUIELELoadSavedGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELELoadSavedGame, 0xc);

class EEUIELELoadScenarioGame : public UIEvent {
public:
    virtual ~EEUIELELoadScenarioGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELELoadScenarioGame, 0xc);

// --- the players -----------------------------------------------------------------------

class EEUIELEChat : public UIEvent {
public:
    EEUIELEChat() {}
    virtual ~EEUIELEChat() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    void SetName(const UWideString &name) { mName = name; }         // (our name)

    UWideString mName;                  // c who says it (our name)
};

ASSERT_SIZE(EEUIELEChat, 0x20);

class EEUIELEIncChangeColor : public UIEvent {
public:
    EEUIELEIncChangeColor(U32 color) { mColor = color; }
    virtual ~EEUIELEIncChangeColor() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    void SetColor(U32 color) { mColor = color; }         // (our name)

    U32 mColor;                         // c the one that's shown (our name)
};

ASSERT_SIZE(EEUIELEIncChangeColor, 0x10);

class EEUIELEDecChangeColor : public UIEvent {
public:
    EEUIELEDecChangeColor(U32 color) { mColor = color; }
    virtual ~EEUIELEDecChangeColor() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    void SetColor(U32 color) { mColor = color; }         // (our name)

    U32 mColor;                         // c the one that's shown (our name)
};

ASSERT_SIZE(EEUIELEDecChangeColor, 0x10);

class EEUIELEChangeCitizenBonus : public UIEvent {
public:
    virtual ~EEUIELEChangeCitizenBonus() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEChangeCitizenBonus, 0xc);

class EEUIELEChangePlayerType : public UIEvent {
public:
    virtual ~EEUIELEChangePlayerType() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEChangePlayerType, 0xc);

class EEUIELEChangeReady : public UIEvent {
public:
    virtual ~EEUIELEChangeReady() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEChangeReady, 0xc);

class EEUIELEChangeTeam : public UIEvent {
public:
    virtual ~EEUIELEChangeTeam() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEChangeTeam, 0xc);

// --- the form --------------------------------------------------------------------------

class EEUIELECancel : public UIEvent {
public:
    virtual ~EEUIELECancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELECancel, 0xc);

class EEUIELEChatKeyboardFocus : public UIEvent {
public:
    virtual ~EEUIELEChatKeyboardFocus() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEChatKeyboardFocus, 0xc);

class EEUIELEStart : public UIEvent {
public:
    virtual ~EEUIELEStart() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEStart, 0xc);

// --- the game's settings ---------------------------------------------------------------

class EEUIELEChangeVictory : public UIEvent {
public:
    virtual ~EEUIELEChangeVictory() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEChangeVictory, 0xc);

class EEUIELEEpochEnd : public UIEvent {
public:
    virtual ~EEUIELEEpochEnd() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEEpochEnd, 0xc);

class EEUIELEGameCheatCodes : public UIEvent {
public:
    virtual ~EEUIELEGameCheatCodes() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameCheatCodes, 0xc);

#ifdef PORT
// The boxes of the rules to choose (EEGameOptions.h) in the form, once it has been read
void AddRuleBoxes(UIForm *form);

class EEUIELEGameRule : public UIEvent {
public:
    explicit EEUIELEGameRule(U32 rule) : mRule(rule) {}
    virtual ~EEUIELEGameRule() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    U32 mRule;
};
#endif

class EEUIELEGameDifficulty : public UIEvent {
public:
    virtual ~EEUIELEGameDifficulty() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameDifficulty, 0xc);

class EEUIELEGameEpochStart : public UIEvent {
public:
    virtual ~EEUIELEGameEpochStart() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameEpochStart, 0xc);

class EEUIELEGameLockSpeed : public UIEvent {
public:
    virtual ~EEUIELEGameLockSpeed() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameLockSpeed, 0xc);

class EEUIELEGameLockTeams : public UIEvent {
public:
    virtual ~EEUIELEGameLockTeams() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameLockTeams, 0xc);

class EEUIELEGameMapSize : public UIEvent {
public:
    virtual ~EEUIELEGameMapSize() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameMapSize, 0xc);

class EEUIELEGameMapType : public UIEvent {
public:
    virtual ~EEUIELEGameMapType() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameMapType, 0xc);

class EEUIELEGameRecordGames : public UIEvent {
public:
    virtual ~EEUIELEGameRecordGames() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameRecordGames, 0xc);

class EEUIELEGameResources : public UIEvent {
public:
    virtual ~EEUIELEGameResources() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameResources, 0xc);

class EEUIELEGameRevealMap : public UIEvent {
public:
    virtual ~EEUIELEGameRevealMap() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameRevealMap, 0xc);

class EEUIELEGameSpeed : public UIEvent {
public:
    virtual ~EEUIELEGameSpeed() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameSpeed, 0xc);

class EEUIELEGameTeamIslands : public UIEvent {
public:
    virtual ~EEUIELEGameTeamIslands() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameTeamIslands, 0xc);

class EEUIELEGameType : public UIEvent {
public:
    virtual ~EEUIELEGameType() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameType, 0xc);

class EEUIELEGameUnitLimit : public UIEvent {
public:
    virtual ~EEUIELEGameUnitLimit() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameUnitLimit, 0xc);

class EEUIELEGameVariant : public UIEvent {
public:
    virtual ~EEUIELEGameVariant() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameVariant, 0xc);

class EEUIELEGameWondersForVictory : public UIEvent {
public:
    virtual ~EEUIELEGameWondersForVictory() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEGameWondersForVictory, 0xc);

#endif
