// The controls of the scenario editor's page of the units (EESEUnit; the classes from RTTI): the
// list of what can be placed with its six kinds, the list of the units in the selected ones, and
// the buttons that turn a unit and take one out.
#ifndef EE_EESEUNITCONTROLS_H
#define EE_EESEUNITCONTROLS_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIButton.h"
#include "../lle/UILBString.h"
#include "../lle/UIRadioButton.h"

#include <vector>

class EEUnit;

// their numbers in the form (our names)
enum {
    kUnitTypeFirst = 0x406,                     // six of them
    kUnitCargoList = 0x3f2
};

// The classes that can be placed
class EEUIFSELBUnitList : public UILBString {
public:
    // how it's sorted (our names)
    enum {
        kSortByName = 0,
        kSortByEpoch = 1,
        kSortByFamily = 2
    };

    EEUIFSELBUnitList(U32 id, UNCHANGED std::vector<UWideString> &lines, GEFont *font, bool autoSelect,
                      const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index, U32 borderThickness);
    virtual ~EEUIFSELBUnitList() {}

    virtual S32 UpdateKeyboard();

protected:
    virtual void ButtonUp();

public:
    void FUN_005899bc(U32 unitClass);           // adds one where it belongs
    void FUN_00589b13(U32 sorting);

    void RemoveAll()                            // (our name)
    {
        mClasses.clear();
        DeleteAllEntries();
    }
    std::vector<U32> &GetClasses() { return mClasses; }             // of each line (our name)

private:
    typedef bool (*Comparison)(U32 first, U32 second);              // whether the first is before the second

    std::vector<U32> mClasses;                  // 13c of each line (these are our names)
    U32 mSorting;                               // 14c
    Comparison mIsBefore;                       // 150
};

ASSERT_SIZE(EEUIFSELBUnitList, 0x154);

bool FUN_00589b52(U32 first, U32 second);       // by epoch,
bool FUN_00589b8e(U32 first, U32 second);       // by name,
bool FUN_00589c0f(U32 first, U32 second);       // by family

// What the selected units have in them
class EEUIFSELBCargoList : public UILBString {
public:
    EEUIFSELBCargoList(U32 id, UNCHANGED std::vector<UWideString> &lines, GEFont *font, bool autoSelect,
                       const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index,
                       U32 borderThickness);
    virtual ~EEUIFSELBCargoList() {}

    void FUN_00589d3e(EEUnit *unit);            // adds one where its name belongs
    void FUN_00589e29();                        // deletes the one that is chosen

    void RemoveAll()                            // (our name)
    {
        mUnits.clear();
        DeleteAllEntries();
    }

    EEUnit *GetUnit(U32 index) { return mUnits[index]; }            // (our name)

private:
    std::vector<EEUnit *> mUnits;               // 13c of each line (our name)
};

ASSERT_SIZE(EEUIFSELBCargoList, 0x14c);

// One of the kinds of units for the list
class EEUIFSEBUnitType : public UIRadioButton {
public:
    EEUIFSEBUnitType(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GE2DPoint &location,
                     U32 width, U32 height, UIForm *form, U32 index, U32 borderThickness, bool isChecked);
    virtual ~EEUIFSEBUnitType() {}

    virtual void Check();
};

ASSERT_SIZE(EEUIFSEBUnitType, 0x114);

// Which way new units look; the selected ones turn, too
class EEUIFSEBRotation : public UIButton {
public:
    enum {
        kDirectionCount = 8                     // our name
    };

    EEUIFSEBRotation(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GE2DPoint &location,
                     U32 width, U32 height, UIForm *form, U32 index, U32 borderThickness);
    virtual ~EEUIFSEBRotation();

    virtual S32 UpdateKeyboard();

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();
    virtual void ButtonUp();

public:
    float FUN_0058a3a7() const;                 // the angle

private:
    void FUN_0058a406();                        // the pictures for the direction
    void FUN_0058a434();                        // turns what is being placed,
    void FUN_0058a5b5();                        // the selected units

    GEBitmap *mBitmaps[4];                      // 104 along the map, pressed; diagonal, pressed (these are our names)
    S32 mDirection;                             // 114 in eighths
    S32 mTurn;                                  // 118 1 or -1 while a button is held
};

ASSERT_SIZE(EEUIFSEBRotation, 0x11c);

class EEUIFSEBRemoveCargo : public UIButton {
public:
    EEUIFSEBRemoveCargo(U32 id, GEBitmap *normal, GEBitmap *focused, GEBitmap *pressed, const GE2DPoint &location,
                        U32 width, U32 height, UIForm *form, U32 index, U32 borderThickness);
    virtual ~EEUIFSEBRemoveCargo() {}

protected:
    virtual void ButtonUp();
};

ASSERT_SIZE(EEUIFSEBRemoveCargo, 0x104);

#endif
