// The form in which a player puts his civilization together (kFormBuilder), and those for its name and its files. It is
// the menu's, too, for a file (EECBCivilizationCreator). Functions outside of any class; the original's names for the
// two files they are from aren't known: ours are CivilizationForms.cpp and CivilizationBuilder.cpp
#ifndef EE_CIVILIZATIONBUILDER_H
#define EE_CIVILIZATIONBUILDER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIEvent.h"

#include <vector>

class Class_0052198c;
class EECBUIListBox;
class EEPlayer;
class FSFileSpec;
class UIBlinkingButton;
class UIFileListBox;
class UIForm;
class UString;
class UWideString;

// The forms and their controls (our names)
const U32 kFormBuilder = 7;
const U32 kFormCivilizationName = 15;
const U32 kFormSaveCivilization = 16;
const U32 kFormLoadCivilization = 17;
const U32 kFormPredefinedCivilizations = 35;
const U32 kBuilderName = 0xc4;
const U32 kBuilderAvailable = 0xcb;             // the bonuses that can be bought,
const U32 kBuilderBought = 0xcc;                // and those he has
const U32 kBuilderPointsSpent = 0xce;
const U32 kBuilderPointsLeftLabel = 0xd1;
const U32 kBuilderPointsLeft = 0xd2;
const U32 kBuilderAccept = 0x1c0;
const U32 kCivilizationNameEdit = 0x19a;        // form 15
const U32 kSaveCivilizationFiles = 0x1a4;       // form 16
const U32 kSaveCivilizationName = 0x232;
const U32 kLoadCivilizationFiles = 0x1a9;       // form 17

// --- the forms (CivilizationForms.cpp) -------------------------------------------------

S32 FUN_00666d90();                             // the name from form 15 goes into the builder
bool FUN_00666e29(UIForm *form, UIFileListBox *&files);         // a form's list of files
UIBlinkingButton *FUN_00666e91();               // the main form's button for the builder
S32 FUN_00666ece(UWideString &name);            // what the builder shows
S32 FUN_00666f43(UWideString &name);            // what is written in form 15,
S32 FUN_00666fbb(UWideString &name);            // and in form 16
bool FUN_00667033(bool isAvailable, unsigned short &bonus, U32 &firstCost, U32 &costIncrease);      // the one selected
S32 FUN_00667082();                             // hides the points left and the button to accept
S32 FUN_006670da();                             // closes all forms
S32 FUN_006670e8(const std::vector<unsigned short> &bought);    // fills both lists
S32 FUN_00667196();                             // opens the builder's form
S32 FUN_006671b2(U32 formID);                   // or another
S32 FUN_006671d9(const UWideString &name);      // shows the name
S32 FUN_00667243(S32 left, S32 all);            // and the points
S32 FUN_006672e0(UIFileListBox *files);         // lists the civilizations' files
S32 FUN_0066743e();                             // saves, with the name from form 16
S32 FUN_0066749a();                             // opens form 15,
S32 FUN_0066754b();                             // form 17,
S32 FUN_0066755a(U32 formID, U32 filesID);      // one with files,
S32 FUN_006675be();                             // and form 16
EECBUIListBox *FUN_00667661(UIForm *form, U32 id);
UIFileListBox *FUN_00667691();
bool FUN_006676c4(UIForm *form, bool isBought, unsigned short bonus);   // moves a line to the other list, 0 for the selected
S32 FUN_006677da();                             // the time is up, or the button was pressed: one of the two forms
S32 FUN_006678f9(UIForm *form, U32 id);         // a list has nothing selected any more
S32 FUN_0066791d(UIForm *form);
S32 FUN_0066792e(UIForm *form);
bool FUN_0066793f();                            // gives all back
S32 FUN_006679ca();                             // a file's name into form 16
S32 FUN_00667a8a(bool isBlinking);              // the button for the civilization's points
S32 FUN_00667af4(unsigned short bonus);         // a bought line moves, with a sound
S32 FUN_00667b45(unsigned short bonus);         // and one that's given back

// --- the builder (CivilizationBuilder.cpp) ---------------------------------------------

bool FUN_00667cf0();                            // whether it can be changed
void FUN_00667cfb(const UWideString &name);
bool FUN_00667d0b();                            // whether anything is new
S32 FUN_00667d16(bool isAccepted);              // closes it
U32 FUN_00667d48();                             // how long a player has for it, in milliseconds,
U32 FUN_00667d4e();                             // and when he's told so
U32 FUN_00667d54();
UString FUN_00667d5a(bool isWhole);             // the civilizations' directory: with "Users\\default\\" before it, if whole
S32 FUN_00667e05();                             // loads the sounds
S32 FUN_00667e4d();
UString FUN_00667e74();                         // the directory, whole
S32 FUN_00667ef7(const UString &name, bool isAnswered);         // saves: asks first if the file is there
void FUN_00668089(UPTR isDone);
S32 FUN_0066838a(const UString &name);          // loads a file for the builder
S32 FUN_00668465(const UString &name, EEPlayer *player);        // or gives a player what is in it
S32 FUN_006685be(const UString &name, const UString &directory, UWideString &nameInFile, std::vector<unsigned short> &bonuses);
void FUN_00668783(unsigned char player, const UWideString &name,
                  const std::vector<unsigned short> &upgrades); // the server's: whether a player can have them
void FUN_00668925(bool isForScenario);
void FUN_0066892f();
S32 FUN_00668967();                             // opens the form
S32 FUN_00668cb2();                             // the list of files to load,
S32 FUN_00668d28();                             // and to save
S32 FUN_00668d2d();                             // the builder for this player's civilization,
S32 FUN_00668d7b(Class_0052198c *civilization, bool isForScenario);    // or for another one
S32 FUN_00668ddc(unsigned short bonus);         // buys one, 0 for the selected,
S32 FUN_00668e9e();                             // and gives the selected one back
S32 FUN_00668f57(UIForm *form, UIEntity *entity);       // asks whether the selected file is to be deleted
void FUN_00668faa(UPTR form);                    // and does it
S32 FUN_0066903a(UIForm *form);                 // asks whether he is content, with points left
void FUN_0066908d(UPTR form);                    // and accepts

// the rest are our names for variables of the original
extern FSFileSpec DAT_009434d0;                 // the file it saves
extern UString DAT_009434c0;                    // the user's directory
extern U32 DAT_0094349c;                        // the sound for a bonus that moves,
extern U32 DAT_00943498;                        // and for one that can't be paid
extern bool DAT_0094351e;                       // it is only looked at
extern bool DAT_008b8fe8;                       // the name was asked for by a button of its own, not to save

S32 FUN_004f43a5(bool canChange);               // nothing (many functions of the original are folded into it)

class EEUIECBCleanUp : public UIEvent {
public:
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIECBCleanUp, 0xc);

class EEUIECBShowOrHideButtons : public UIEvent {
public:
    EEUIECBShowOrHideButtons(bool showsAccept, bool showsExit, bool showsLoad, bool showsSave, bool hidesPoints)
        : mShowsAccept(showsAccept), mShowsExit(showsExit), mShowsLoad(showsLoad), mShowsSave(showsSave),
          mHidesPoints(hidesPoints) {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    // our names
    bool mShowsAccept;                          // c
    bool mShowsExit;                            // d
    bool mShowsLoad;                            // e
    bool mShowsSave;                            // f
    bool mHidesPoints;                          // 10 there is no limit
};

ASSERT_SIZE(EEUIECBShowOrHideButtons, 0x14);

#endif
