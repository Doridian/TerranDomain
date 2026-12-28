// EESETSObject: the tab of the objects on the scenario editor's page of the triggers (from RTTI): units
// that are selected on the map, or a description that finds them (EESMObject).
#ifndef EE_EESETSOBJECT_H
#define EE_EESETSOBJECT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIEditBox.h"
#include "../lle/UIEvent.h"
#include "../lle/UILBString.h"
#include "../lle/UIRadioButton.h"
#include "EESEALasso.h"
#include "EESEAMouseClick.h"
#include "EESETSBaseObject.h"
#include "EESETSComboBoxes.h"

class EESETSEScenarioComboBox;
class EESETSOUnitList;
class EESETSUICBPlayer;
class EESEUICTriggerSelectUnits;
class GEFont;
class UICheckBox;
class UIForm;
class UITextLabel;
class UITriStateCheckBox;

class EESETSObject : public EESETSBaseObject {
public:
    EESETSObject(GEFont *font, UIForm *form, U32 &index);
    virtual ~EESETSObject();
    virtual void FUN_0056d787();
    virtual void FUN_0056d87c();
    virtual void FUN_0056d8a0();
    virtual void FUN_0056d8c4();
    virtual void FUN_0056d8d5();
    virtual void FUN_0056da2f(std::vector<UWideString> &names);
    virtual void FUN_0056d8e7();
    virtual void FUN_0056d919();
    virtual void FUN_0056da41();
    virtual void FUN_0056da64();
    virtual void FUN_0056d88e();
    virtual void FUN_0056dbe0();
    virtual void FUN_0056dc8d();
    virtual void FUN_0056dccf(const GE2DPoint &mouse);
    virtual void FUN_00581950();                // empties the list of the units
    virtual bool FUN_0058223d();                // whether they are selected on the map

    void FUN_0058196e();                        // shows the controls for one way or the other
    void FUN_0058281d();                        // lists the units, and names it unless it has a name of its own
    void FUN_00582c2a(UITriStateCheckBox *box); // what a box is about is there while it's checked
    void FUN_00583475(bool isSelecting) { mIsSelecting = isSelecting; FUN_0058196e(); }
    void ClearUnits() { mUnits.clear(); }       // (our name)

private:
    // these are our names
    std::vector<U32> mUnits;                    // c  the selected ones' IDs
    std::vector<U32> mClasses;                  // 1c the lines of mClass
    std::vector<U32> mSets;                     // 2c and of mType after the types
    UIRadioButton *mSelect;                     // 3c the two ways: they are selected,
    UIRadioButton *mFind;                       // 40 or found by what follows
    UITextLabel *mUnitsLabel;                   // 44
    EESETSOUnitList *mUnitList;                 // 48
    unsigned char mUnknown4c[4];
    UITextLabel *mFromLabel;                    // 50 how many there have to be
    UIEditBox *mFrom;                           // 54
    UITextLabel *mToLabel;                      // 58
    UIEditBox *mTo;                             // 5c
    UICheckBox *mFindsAnew;                     // 60
    UITextLabel *mPlayersLabel;                 // 64
    EESETSUICBPlayer *mPlayers;                 // 68
    UITextLabel *mTypeLabel;                    // 6c
    UIComboBox *mType;                          // 70 types and sets of units
    UITextLabel *mClassLabel;                   // 74
    UITextLabel *mAmongLabel;                   // 78
    UIComboBox *mClass;                         // 7c
    UITriStateCheckBox *mInArea;                // 80
    EESETSEScenarioComboBox *mArea;             // 84
    UITriStateCheckBox *mIsNear;                // 88
    UIComboBox *mDistance;                      // 8c
    UIComboBox *mNearObject;                    // 90
    UIComboBox *mAmong;                         // 94
    UITriStateCheckBox *mInRange;               // 98
    UIComboBox *mProperty;                      // 9c
    UITextLabel *mRangeFromLabel;               // a0
    UIEditBox *mRangeFrom;                      // a4
    UITextLabel *mRangeToLabel;                 // a8
    UIEditBox *mRangeTo;                        // ac
    UITextLabel *mPercentLabel;                 // b0
    UICheckBox *mInPercent;                     // b4
    UITriStateCheckBox *mIsVisible;             // b8 EESMObject's mUnknown74
    EESETSUICBPlayer *mVisiblePlayers;          // bc and mUnknown58, which nothing asks (docs/BUGS.md)
    UITriStateCheckBox *mIsDoing;               // c0 78
    UIComboBox *mState;                         // c4 and 5c
    UITriStateCheckBox *mIsSelected;            // c8 7c
    EESETSUICBPlayer *mSelectedPlayers;         // cc and 60
    EESEUICTriggerSelectUnits *mSelectUnits;    // d0
    EESEAMouseClick *mClick;                    // d4
    EESEALasso *mLasso;                         // d8
    bool mIsSelecting;                          // dc

    static bool DAT_008ada00;                   // the classes aren't listed yet
};

ASSERT_SIZE(EESETSObject, 0xe0);

// A number of the tab: Enter writes it
class EESETSAEditBox : public UIEditBox {
public:
    EESETSAEditBox(U32 id, GEFont *font, U32 maxCharacters, bool isNumeric, const GE2DPoint &location, U32 width, U32 height,
                   UIForm *form, U32 index, U32 borderThickness)
        : UIEditBox(id, font, maxCharacters, isNumeric, GERectangle(location, width, height), form, index, borderThickness,
                    false, false) {}

protected:
    virtual void ProcessEnterKey();
};

ASSERT_SIZE(EESETSAEditBox, 0x1e0);

// A list of the tab: the object gets another name with it
class EESETSAComboBox : public UIComboBox {
public:
    EESETSAComboBox(U32 id, U32 textBoxType, const std::vector<UWideString> &lines, GEFont *font, const GE2DPoint &location,
                    U32 width, U32 listHeight, UIForm *form, U32 index, U32 maxCharacters, U32 borderThickness);

protected:
    virtual void ChangeSelection();
};

ASSERT_SIZE(EESETSAComboBox, 0xe0);

// The selected units: a click on a line posts its event each time
class EESETSOUnitList : public UILBString {
public:
    EESETSOUnitList(U32 id, UNCHANGED std::vector<UWideString> &lines, GEFont *font, bool autoSelect, const GE2DPoint &location,
                    U32 width, U32 height, UIForm *form, U32 index, U32 borderThickness)
        : UILBString(id, lines, font, autoSelect, GERectangle(location, width, height), form, index, borderThickness) {}

    virtual ~EESETSOUnitList() {}
    virtual void ChangeSelectionIndex(U32 index, bool shouldTrigger, bool shouldScroll);
};

ASSERT_SIZE(EESETSOUnitList, 0x13c);

// Selecting on the map, while the tab is there
class EESETSAMouseClick : public EESEAMouseClick {
public:
    virtual void FUN_0040164c();
};

ASSERT_SIZE(EESETSAMouseClick, 0x10);

class EESETSALasso : public EESEALasso {
public:
    virtual void FUN_0040164c();
};

ASSERT_SIZE(EESETSALasso, 0x10);

// One of the two ways was chosen
class EESEEObjectDetail : public UIEvent {
public:
    virtual ~EESEEObjectDetail() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEObjectDetail, 0xc);

// A box was checked or not
class EESEEObjectCheck : public UIEvent {
public:
    virtual ~EESEEObjectCheck() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEObjectCheck, 0xc);

// The camera goes to a unit of the list
class EESEEObjectUnitSelect : public UIEvent {
public:
    virtual ~EESEEObjectUnitSelect() {}
    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEObjectUnitSelect, 0xc);

#endif
