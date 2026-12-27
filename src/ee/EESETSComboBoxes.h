// The combo boxes of the tabs on the scenario editor's page of the triggers (from RTTI). Most give the
// entry that is worked on its name anew when something else is chosen, if it still has one that was made.
#ifndef EE_EESETSCOMBOBOXES_H
#define EE_EESETSCOMBOBOXES_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIComboBox.h"

#include <vector>

// A condition's
class EESETSCComboBox : public UIComboBox {
public:
    EESETSCComboBox(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font, const GE2DPoint &location,
                    U32 width, U32 listHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness);

protected:
    virtual void ChangeSelection();
};

ASSERT_SIZE(EESETSCComboBox, 0xe0);

// An effect's
class EESETSEComboBox : public UIComboBox {
public:
    EESETSEComboBox(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font, const GE2DPoint &location,
                    U32 width, U32 listHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness);

protected:
    virtual void ChangeSelection();
};

ASSERT_SIZE(EESETSEComboBox, 0xe0);

// What EESETSEScenarioComboBox has the names of (our names)
enum {
    kReferenceTriggers = 0,
    kReferenceConditions = 1,                   // those of the objects, too
    kReferenceEffects = 2,
    kReferenceObjects = 3,
    kReferenceAreas = 4
};

// Another entry of the scenario: the right button goes to it
class EESETSEScenarioComboBox : public UIComboBox {
public:
    EESETSEScenarioComboBox(U32 tab, U32 kind, U32 id, U32 textBoxType, std::vector<UWideString> lines, GEFont *font,
                            const GE2DPoint &location, float width, U32 listHeight, UIForm *form, U32 index,
                            U32 maxCharacters, U32 borderThickness);
    virtual ~EESETSEScenarioComboBox() {}

protected:
    virtual S32 MouseRButtonUp();
    virtual void ChangeSelection();

public:
    // these are our names
    U32 mKind;                                  // e0
    U32 mTab;                                   // e4 whose it is; a condition's says effect's
};

ASSERT_SIZE(EESETSEScenarioComboBox, 0xe8);

// A condition or an effect of a trigger: the right button goes to it
class EESETSTriggerUIComboBox : public UIComboBox {
public:
    EESETSTriggerUIComboBox(U32 kind, U32 id, U32 textBoxType, std::vector<UWideString> lines, GEFont *font,
                            const GE2DPoint &location, float width, U32 listHeight, UIForm *form, U32 index,
                            U32 maxCharacters, U32 borderThickness);
    virtual ~EESETSTriggerUIComboBox() { mKind = 0; }

protected:
    virtual S32 MouseRButtonUp();

private:
    U32 mKind;                                  // e0 as EESETSEScenarioComboBox's (our name)
};

ASSERT_SIZE(EESETSTriggerUIComboBox, 0xe4);

// The numbers of the players in a condition and so on (our names). From the seventh on they count the
// players
enum {
    kWhichPlayers = 7,
    kWhichPlayersMask = 0xde                    // those that EESETSUICBPlayer usually has
};

// Which player, or which of them
class EESETSUICBPlayer : public UIComboBox {
public:
    EESETSUICBPlayer(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font, const GE2DPoint &location,
                     U32 width, U32 listHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness);
    virtual ~EESETSUICBPlayer();

    U32 FUN_00586d28() const;                   // what is chosen
    void FUN_00586d87(U32 which);               // chooses it
    void FUN_00586dde();                        // makes the lines
    void SetShown(U32 shown) { mShown = shown; FUN_00586dde(); }        // (our name)

protected:
    virtual void ChangeSelection();

public:
    // these are our names
    U32 mShown;                                 // e0 a bit for each that is among the lines, the last for all players
    U32 mPlayerCount;                           // e4
};

ASSERT_SIZE(EESETSUICBPlayer, 0xe8);

#endif
