// The controls of the scenario editor's page of the players (EESEPlayerScreen; the classes from
// RTTI): its tabs, the buttons that move technologies from one list to the other, those of the
// diplomacy, and what they post.
#ifndef EE_EESEPLAYERCONTROLS_H
#define EE_EESEPLAYERCONTROLS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/TMTimer.h"
#include "../lle/UIButton.h"
#include "../lle/UIComboBox.h"
#include "../lle/UIESliderChange.h"
#include "../lle/UIEvent.h"
#include "../lle/UIRadioButton.h"
#include "EEAction.h"

#include <vector>

class GEBitmap;
class UIForm;

// their numbers in the form (our names)
enum {
    kPlayersTabStart = 0x12c,
    kPlayersTabTechnologies = 0x12d,
    kPlayersResourcesLabel = 0x12e,
    kPlayersResourceLabelFirst = 0x12f,         // five of them
    kPlayersStartEpochLabel = 0x13b,
    kPlayersNameLabel = 0x13d,                  // of all rows
    kPlayersCivilizationLabel = 0x13e,
    kPlayersPlayerLabel = 0x13f,
    kPlayersWorldLabel = 0x143,
    kPlayersSetAll = 0x144,
    kPlayersPlayerToEditLabel = 0x145,
    kPlayersUnitTypesLabel = 0x146,
    kPlayersAvailableLabel = 0x147,
    kPlayersUnavailableLabel = 0x148,
    kPlayersUnitTypeFirst = 0x14a,              // four of them
    kPlayersToUnavailable = 0x156,
    kPlayersToAvailable = 0x157,
    kPlayersAllToUnavailable = 0x158,
    kPlayersAllToAvailable = 0x159,
    kPlayersTabDiplomacy = 0x15a,
    kPlayersCountLabel = 0x15b,
    kPlayersCount = 0x15c,
    kPlayersTabPlayers = 0x15d,
    kPlayersDisplayEpoch = 0x15e,
    kPlayersUnitLimitLabel = 0x15f,
    kPlayersUnitLimit = 0x160,
    kPlayersPerPlayerLabel = 0x161,
    kPlayersPerPlayer = 0x162,
    kPlayersWondersLabel = 0x163,
    kPlayersWonders = 0x164,
    kPlayersWondersValue = 0x165,
    kPlayersVictoryAllowed = 0x166,
    kPlayersLockTeams = 0x167,
    kPlayersCheatCodes = 0x168,
    kPlayersUnitImprovements = 0x169,
    kPlayersUnitLimitValue = 0x16a,
    kPlayersEndEpochLabel = 0x16b,
    kPlayersComputerOnlyLabel = 0x16c,
    kPlayersComputerOnlyLabel2 = 0x16d,
    kPlayersSharingLabel = 0x16e,
    kPlayersSharingLabel2 = 0x16f,
    kPlayersTabComputer = 0x170,
    kPlayersComputerLabelFirst = 0x171,         // nine of them
    kPlayersDiplomacyLabel = 0x17a,
    kPlayersOptionsLabel = 0x17b,
#ifdef PORT
    kPlayersCarbon = 0x17c,                    // The Art of Conquest's
#endif
    kPlayersRowFirst = 0x190,                   // the players' own
    kPlayersDiplomacyFirst = 0x4b0
};

// The form's groups of controls (our names)
enum {
    kPlayersGroup = 4,                          // of the first three tabs
    kPlayersTechnologiesGroup = 5,
    kPlayersDiplomacyGroup = 8
};

// The pages in the page (our names)
enum {
    kPlayersPageStart = 0,                      // resources and epochs
    kPlayersPagePlayers = 1,                    // names, civilizations, colours
    kPlayersPageComputer = 2,
    kPlayersPageTechnologies = 3,
    kPlayersPageDiplomacy = 4
};

// The technologies are shown with their epochs, or not
class EESEEDisplayEpoch : public UIEvent {
public:
    virtual ~EESEEDisplayEpoch() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEDisplayEpoch, 0xc);

// The end's list has only the epochs from the start's on
class EESEEChangeStartEpoch : public UIEvent {
public:
    EESEEChangeStartEpoch(UIComboBox *endEpoch) : mEndEpoch(endEpoch) {}
    virtual ~EESEEChangeStartEpoch() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    UIComboBox *mEndEpoch;                      // c  (our name)
};

ASSERT_SIZE(EESEEChangeStartEpoch, 0x10);

// The limit of all units is shown, and each player's part of it
class EESEEGameUnitLimit : public UIESliderChange {
public:
    EESEEGameUnitLimit(UITextLabel *label) : UIESliderChange(label, 1.0f, 0) {}
    virtual ~EESEEGameUnitLimit() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEGameUnitLimit, 0x24);

// All players get what the world's row has
class EESEPSSetPlayers : public UIButton {
public:
    EESEPSSetPlayers(const GE2DPoint &location, GEFont *font, UIForm *form, U32 index);
    virtual ~EESEPSSetPlayers() {}

protected:
    virtual void ButtonUp();
};

ASSERT_SIZE(EESEPSSetPlayers, 0x104);

// Moves the technology that is chosen, or all of them, to the other list
class EESEBSelect : public UIButton {
public:
    EESEBSelect(U32 id, const GE2DPoint &location, UIForm *form, GEFont *font, U32 index);
    virtual ~EESEBSelect() {}

protected:
    virtual void ButtonDown();
    virtual void ButtonUp();

private:
    void FUN_00563603();                        // moves them

    static TMPoll DAT_00919dd0;                 // before it repeats,
    static TMPoll DAT_00919da8;                 // and then
};

ASSERT_SIZE(EESEBSelect, 0x104);

class EESETab : public UIRadioButton {
public:
    EESETab(U32 id, const GE2DPoint &location, GEFont *font, UIForm *form, U32 index, bool isChecked);
    virtual ~EESETab() {}

    virtual void Check();
};

ASSERT_SIZE(EESETab, 0x114);

// The kinds of technologies
class EESERBUnitTypes : public UIRadioButton {
public:
    EESERBUnitTypes(U32 id, const UWideString &text, GEFont *font, const GE2DPoint &location, U32 width, U32 height,
                    UIForm *form, U32 index, U32 borderThickness, bool staysPressed, bool isChecked);
    virtual ~EESERBUnitTypes() {}

    virtual void Check();
};

ASSERT_SIZE(EESERBUnitTypes, 0x114);

// How many players there are
class EESECBMaxPlayer : public UIComboBox {
public:
    EESECBMaxPlayer(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font, const GE2DPoint &location,
                    U32 width, U32 listHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness);
    virtual ~EESECBMaxPlayer() {}

protected:
    virtual void ChangeSelection();
};

ASSERT_SIZE(EESECBMaxPlayer, 0xe0);

// Two players are allies or enemies
class EESEUIBDiplomacy : public UIButton {
public:
    EESEUIBDiplomacy(U32 id, const GE2DPoint &location, UIForm *form, U32 index, U32 borderThickness);
    virtual ~EESEUIBDiplomacy() {}

protected:
    virtual void ButtonUp();

public:
    static void FUN_00566f6e(UIForm *form);     // makes the pictures
    static void FUN_005671e0();                 // and lets go of them
    void FUN_00567211();                        // shows what they are

    U32 mIsEnemy;                               // 104 (our name)

private:
    // by what they are
    static GEBitmap *DAT_00919e38[2];
    static GEBitmap *DAT_00919e40[2];           // focused
    static GEBitmap *DAT_00919e48[2];           // pressed
};

ASSERT_SIZE(EESEUIBDiplomacy, 0x108);

class EESEAChangeWorldPlayerCount : public EEAction {
public:
    EESEAChangeWorldPlayerCount(U32 count) : mCount(count) {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

private:
    U32 mCount;                                 // c  with the world (our name)
};

ASSERT_SIZE(EESEAChangeWorldPlayerCount, 0x10);

#endif
