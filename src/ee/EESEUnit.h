// EESEUnit: the scenario editor's page of the units (from RTTI): they are placed, selected, moved,
// turned and deleted there.
#ifndef EE_EESEUNIT_H
#define EE_EESEUNIT_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GERectangle.h"
#include "../lle/GERhombus.h"
#include "../lle/UIEvent.h"
#include "EEUIBuildGate.h"
#include "EEUIFSEMainGroup.h"

class Class_00594c3f;
class EESEALasso;
class EESEAMouseClick;
class EESEAMoveUnit;
class EESEAPlaceGate;
class EESEAPlaceUnit;
class EESEAPlaceWall;
class EEUICCommandUnits;
class EEUICSelectUnits;
class EEUIFSEBRotation;
class EEUIFSELBCargoList;
class EEUIFSELBUnitList;
class EEUnit;
class GEBitmap;
class GEFont;
class UIButton;
class UIComboBox;
class UIForm;
class UIRadioButton;
class UITextLabel;

// The game's own, with the editor's actions instead of the players' orders
class EESEUIBuildWall : public EEUIBuildWall {
public:
    virtual void FUN_0063fb2d();
    virtual void FUN_0063fdb4();
};

class EESEUIBuildGate : public EEUIBuildGate {
public:
    virtual void FUN_0063fb2d();
    virtual void FUN_0063fb12(const GE2DPoint &point, S32 direction);
};

// The controls' numbers in the form (our names)
enum {
    kUnitWorld = 0x3e8,
    kUnitPlayer = 0x3ea,
    kUnitSortLabel = 0x3ed,
    kUnitSortFirst = 0x3ee,                     // three of them
    kUnitList = 0x3f1,
    kUnitCargoLabel = 0x3f3,
    kUnitRemoveCargo = 0x3f4,
    kUnitRotation = 0x3f5,
    kUnitSelectUnits = 0x3f6,
    kUnitCommandUnits = 0x3f7,
    kUnitInfoFirst = 0x41a
};

// The list of the classes is made anew: another owner, order or kind is chosen (from RTTI)
class EEUIFSEESortUnitList : public UIEvent {
public:
    virtual ~EEUIFSEESortUnitList() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

class EESEUnit : public EEUIFSEMainGroup {
public:
    // whose units they are: GetUnknown130 (our names)
    enum {
        kOwnerWorld = 0,
        kOwnerPlayer = 1,
        kOwnerNone = 2
    };

    // index counts the controls on
    EESEUnit(U32 &index, UIForm *form, GEFont *font, UIComboBox *players);
    virtual ~EESEUnit();
    virtual void FUN_0058b9f4();
    virtual void FUN_0058bd25();
    virtual void FUN_0058be5d(const GERectangle &rectangle);
    virtual void FUN_0058bf37();
    virtual void FUN_0058c4f1(const GE2DPoint &mouse);
    virtual void FUN_0058c780();

    void FUN_0058b97f();                        // the wall is placed,
    void FUN_0058b9d7();                        // and it's over
    void FUN_0058bc86();                        // the gate,
    void FUN_0058bcd0();                        // and it's over
    void FUN_0058bd07();                        // the class is chosen anew, if one is being placed
    void FUN_0058bdeb(bool isShown);            // the list of the units in one, with its button
    void FUN_0058be4b(EEUnit *unit);            // shows it, NULL for none
    U32 FUN_0058becb() const;                   // 0 for the world's units, 1 for the player's, 2 for neither
    float FUN_0058bef0();                       // which way a new unit is turned
    U32 FUN_0058befb() const;                   // which of the three kinds of order the list has
    void FUN_0058c025(const GE2DPoint &mouse);  // what is chosen in the list is to be placed
    void FUN_0058c1df();                        // the units in the selected ones
    void FUN_0058c2f5();                        // fills the list of classes

    U32 FUN_0058bf31() const;                   // the type that is chosen: DAT_00919e68

    EEUICSelectUnits *GetSelectUnits() const { return mSelectUnits; }       // (our name)

    GERhombus mRhombus;                         // 4
    EESEUIBuildWall mWall;                      // 1c
    EESEUIBuildGate mGate;                      // 3c
    GERectangle mListRectangle;                 // 5c
    GE3DPoint mUnknown6c;                       // no function reads these three
    GE2DPoint mUnknown78;
    GE2DPoint mUnknown80;
    GEBitmap *mListBackground;                  // 88
    EEUIFSELBUnitList *mUnitList;               // 8c
    UIButton *mUnitTypes[6];                    // 90 EEUIFSEBUnitType
    UIRadioButton *mSortButtons[3];             // a8
    Class_00594c3f *mUnitInfo;                  // b4 what the first selected one is
    EEUIFSEBRotation *mRotation;                // b8
    EEUIFSELBCargoList *mCargoList;             // bc
    UIButton *mRemoveCargo;                     // c0
    UIEvent *mSortEvent;                        // c4
    UITextLabel *mSortLabel;                    // c8
    UIRadioButton *mWorldButton;                // cc
    UIRadioButton *mPlayerButton;               // d0
    UITextLabel *mCargoLabel;                   // d4
    UIComboBox *mPlayers;                       // d8 the form's
    GEBitmap *mTypeBitmaps[12];                 // dc
    EEUICSelectUnits *mSelectUnits;             // 10c where they're selected
    EEUICCommandUnits *mCommandUnits;           // 110 an EESEUICCommandUnits
    EESEAMouseClick *mClick;                    // 114
    EESEALasso *mLasso;                         // 118
    EESEAPlaceUnit *mPlaceUnit;                 // 11c
    EESEAPlaceGate *mPlaceGate;                 // 120
    EESEAPlaceWall *mPlaceWall;                 // 124
    EESEAMoveUnit *mMoveUnit;                   // 128
    // what the list shows
    U32 mShownType;                             // 12c
    U32 mShownSorting;                          // 130
    U32 mShownOwner;                            // 134
    U32 mUnitUnderMouse;                        // 138 its ID, -1 without
    bool mIsPlacing;                            // 13c
    bool mIsPlacingWall;                        // 13d
    bool mIsPlacingGate;                        // 13e
    bool mIsMovingGate;                         // 13f it was there already, and the button is still held

    static U32 DAT_00919e68;                    // the type that is chosen
};

ASSERT_SIZE(EESEUnit, 0x140);

#endif
