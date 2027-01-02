// The part of the scenario editor's page of the players (EESEPlayerScreen) that has what the players
// are to each other, and the game's options. The class has no RTTI.
#ifndef EE_CLASS_005672AC_H
#define EE_CLASS_005672AC_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EESEUIBDiplomacy;
class UICheckBox;
class UIForm;
class UISlider;
class UITextLabel;

class Class_005672ac {
public:
    Class_005672ac(U32 &index, U32 &id, UIForm *form);          // both count on
    ~Class_005672ac();

    void FUN_00568279(U32 playerCount);         // shows those of so many, without the world
    void FUN_0056842d();                        // shows what the world has,
    void FUN_005688b9();                        // and writes it

private:
    void FUN_0056835a(U32 player, U32 &index, U32 &id, UIForm *form);       // a player's buttons
    void FUN_005685a3(U32 &index, U32 &id, UIForm *form);                   // the numbers and names around them
    U32 FUN_00568acc(U32 player) const;         // which of mButtons is his first: with the next player

    // these are our names
    UITextLabel *mLabel;                        // 0
    UITextLabel *mOptionsLabel;                 // 4
    UITextLabel *mNames[15];                    // 8  of the players from the first on
    UITextLabel *mColumns[15];                  // 44 the numbers, from 2 on,
    UITextLabel *mRows[15];                     // 80 and from 1 on
    UITextLabel *mUnitLimitLabel;               // bc
    UITextLabel *mUnitLimitValue;               // c0
    UITextLabel *mPerPlayerLabel;               // c4
    UITextLabel *mPerPlayer;                    // c8
    UITextLabel *mWondersLabel;                 // cc
    UITextLabel *mWondersValue;                 // d0
    UISlider *mUnitLimit;                       // d4
    UISlider *mWonders;                         // d8
    UICheckBox *mVictoryAllowed;                // dc
    UICheckBox *mLockTeams;                     // e0
    UICheckBox *mCheatCodes;                    // e4
    UICheckBox *mUnitImprovements;              // e8
#ifdef PORT
    UICheckBox *mCarbon;                       // The Art of Conquest's, or NULL
#endif
    EESEUIBDiplomacy **mButtons;                // ec
};

ASSERT_SIZE(Class_005672ac, 0xf0);

#endif
