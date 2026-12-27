// A line of the scenario editor's page of the players (EESEPlayerScreen): what one player has, or
// the one of the world with which all are set at once. The class has no RTTI.
#ifndef EE_CLASS_00569046_H
#define EE_CLASS_00569046_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEUIBColor;
class GEFont;
class UICheckBox;
class UIComboBox;
class UIEditBox;
class UIForm;
class UISlider;
class UITextLabel;

class Class_00569046 {
public:
    Class_00569046(U32 &id, float y, GEFont *font, U32 &index, U32 player, UIForm *form, bool isWorld);     // ids and indices count on
    ~Class_00569046();

    void FUN_0056a144(const Class_00569046 *other);     // takes over what is shown now
    void FUN_0056a380(U32 page, U32 player);            // shows what belongs to a page (kPlayersPage...)
    void FUN_0056a4db();                                // hides everything
    void FUN_0056a5b1(U32 player);                      // gives the player the epochs
    void FUN_0056a60b(U32 player);                      // shows what the player has; 0 only gets the civilizations
    void FUN_0056ab3f(U32 player);                      // writes it

private:
    // these are our names
    UITextLabel *mLabel;                        // 0  NULL for the world's
    UIEditBox *mResources[5];                   // 4
    UIComboBox *mStartEpoch;                    // 18
    UIComboBox *mEndEpoch;                      // 1c from the first one on
    EEUIBColor *mColor;                         // 20 this and the next: NULL for the world's
    UIEditBox *mName;                           // 24
    UIComboBox *mCivilization;                  // 28 none, the game's, and files
    UICheckBox *mComputerOnly;                  // 2c NULL for the world's
    UICheckBox *mSharesSight;                   // 30 NULL for the world's
    UICheckBox *mPlays;                         // 34 from here on it's of a computer player
    UICheckBox *mPaysOnePercent;                // 38
    UICheckBox *mAttacks;                       // 3c
    UICheckBox *mDefends;                       // 40
    UICheckBox *mBuildsAndRepairs;              // 44
    UICheckBox *mExplores;                      // 48
    UICheckBox *mIgnoresHumansLevel;            // 4c
    UICheckBox *mGathers;                       // 50
    UISlider *mCitizenShare;                    // 54 in hundredths
    UITextLabel *mCitizenShareLabel;            // 58
};

ASSERT_SIZE(Class_00569046, 0x5c);

#endif
