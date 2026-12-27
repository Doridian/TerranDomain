// EESEPlayerScreen: the scenario editor's page of the players (from RTTI): how many there are and
// what each starts with, his name, civilization and colour, how the computer plays for him, which
// technologies he has, and what the players are to each other.
#ifndef EE_EESEPLAYERSCREEN_H
#define EE_EESEPLAYERSCREEN_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIComboBox.h"
#include "../lle/UILBString.h"
#include "EESEPlayerControls.h"
#include "EEUIFSEMainGroup.h"
#include "EEWorld.h"

#include <vector>

class Class_00569046;
class Class_005672ac;
class EESEBSelect;
class EESECBMaxPlayer;
class EESEPSSetPlayers;
class EESERBUnitTypes;
class EESETab;
class EESEUITechListBox;
class GEFont;
class UICheckBox;
class UIForm;
class UITextLabel;

class EESEPlayerScreen : public EEUIFSEMainGroup {
public:
    // index counts the controls on
    EESEPlayerScreen(U32 &index, UIForm *form, GEFont *font, UIComboBox *players);
    virtual ~EESEPlayerScreen();
    virtual void FUN_0058bd25();
    virtual void FUN_005662ca();
    virtual void FUN_0058bf37();
    virtual void FUN_0056643d();
    virtual void FUN_0058c4f1(const GE2DPoint &) {}

    void FUN_00563d1b(U32 count);               // so many players, without the world
    U32 FUN_005660de() const;                   // how many players there are
    void FUN_005660fd();                        // it shows what the world has
    void FUN_00566417(U32 player, bool keepsState);     // his technologies are to be made anew
    void FUN_00566571();                        // all get what the row above them has
    void FUN_0056676c();                        // the lists have the kind that is chosen
    void FUN_00566887(U32 page);                // kPlayersPageStart and so on
    void FUN_00566d62();                        // the lists' lines are made anew

    EEPlayer *FUN_005898b3() const;             // whose technologies they are
    void SetHasNewColor() { mUnknown136 = true; }       // (our name)

private:
    // a player's technologies (our names)
    struct Change {
        Change() { mIsNew = false; mKeepsState = false; }

        bool mIsNew;                            // they are to be made anew,
        bool mKeepsState;                       // with what he has
    };

    U32 GetPlayerCount() const                  // FUN_005660de's (our name)
    {
        U32 selection;

        mCount->GetListBox()->GetCurrentSelection(selection);
        return selection + 2;
    }
    void FUN_00563eb8(U32 &index, UIForm *form, GEFont *font);      // makes the controls of all pages but
    void FUN_0056575b(U32 &index, UIForm *form, GEFont *font);      // the technologies'
    void FUN_005665a4();                        // writes the players' settings
    void FUN_005665f7();                        // the technologies' kinds

    // these are our names
    EESETab *mStartTab;                         // 4
    EESETab *mPlayersTab;                       // 8
    EESETab *mComputerTab;                      // c
    EESETab *mTechnologiesTab;                  // 10
    EESETab *mDiplomacyTab;                     // 14
    UITextLabel *mResourcesLabel;               // 18
    UITextLabel *mResourceLabels[5];            // 1c
    UITextLabel *mStartEpochLabel;              // 30
    UITextLabel *mEndEpochLabel;                // 34
    UITextLabel *mCivilizationLabel;            // 38
    UITextLabel *mPlayerLabel;                  // 3c
    UITextLabel *mComputerOnlyLabels[2];        // 40
    UITextLabel *mSharingLabels[2];             // 48
    UITextLabel *mAllPlayersLabel;              // 50
    UITextLabel *mCountLabel;                   // 54
    UITextLabel *mComputerLabels[9];            // 58
    EESECBMaxPlayer *mCount;                    // 7c
    Class_00569046 *mRows[17];                  // 80 the first is for all: mSetAll
    EESEPSSetPlayers *mSetAll;                  // c4
    UITextLabel *mTechnologiesPlayerLabel;      // c8
    UITextLabel *mUnitTypesLabel;               // cc
    UITextLabel *mAvailableLabel;               // d0
    UITextLabel *mUnavailableLabel;             // d4
    UIComboBox *mPlayers;                       // d8 the form's
    EESERBUnitTypes *mUnitTypes[4];             // dc
    EESEUITechListBox *mAvailable;              // ec
    EESEUITechListBox *mUnavailable;            // f0
    EESEBSelect *mSelectButtons[4];             // f4
    UICheckBox *mDisplayEpoch;                  // 104
    Class_005672ac *mDiplomacy;                 // 108
    U32 mUnknown10c;                            // 10c
    U32 mPage;                                  // 110 kPlayersPageStart and so on
    Change mChanges[17];                        // 114
    bool mUnknown136;                           // 136 a player has another color

    // the technologies by what they make
    static std::vector<S32> DAT_00919e28;       // units,
    static std::vector<S32> DAT_00919e10;       // buildings,
    static std::vector<S32> DAT_00919e00;       // those of kUnitSet27,
    static std::vector<S32> DAT_00919df0;       // and nothing
};

ASSERT_SIZE(EESEPlayerScreen, 0x138);

#endif
