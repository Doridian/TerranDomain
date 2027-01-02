// EEUIFMGStatusBox: what the panel shows of the selected units besides their buttons: name, owner, picture, hit
// points, power, and the attributes with what they have been improved to.
// "User Interface Thread\EEUIFMGStatusBox.cpp", from which the name is.
#ifndef EE_EEUIFMGSTATUSBOX_H
#define EE_EEUIFMGSTATUSBOX_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GERectangle.h"

class EEComplexUnit;
class EEUICPortrait;
class EEUIFMGAttribute;
class EEUIFMGStatusBar;
class EEUnit;
class EEUnitClass;
class GEBitmap;
class UIControl;
class UIForm;
class UITextLabel;
class UWideString;

enum { kMaxAttributes = 9 };            // "keeuifmgsbMaxAttributes"
enum { kFirstColumnSize = 5 };          // so many of them are below the picture, the others beside (our name)

// The attributes, by their places in EEUIFMGStatusBox::mPlaces (our names)
enum EEStatusAttribute {
    kStatusAttack = 0,
    kStatusRange = 1,
    kStatusSpeed = 2,
    kStatusAreaEffect = 3,
    kStatusShock = 4,                   // the six kinds of armor
    kStatusPierce = 5,
    kStatusArrow = 6,
    kStatusGun = 7,
    kStatusMissile = 8,
    kStatusLaser = 9,
    kStatusRepair = 10,
    kStatus11 = 11,                     // never there
    kStatus1b0 = 12,                    // dbobjects.field_1b0
    kStatus13 = 13,
    kStatusCount = 14
};

#ifdef PORT
const U32 kPictureCount = 50;                   // two more of The Art of Conquest
#else
const U32 kPictureCount = 48;                   // (our name)
#endif

struct Picture_00942eb8 {
    GERectangle mRectangle;                     // on the texture
    GEBitmap *mBitmap;
};

ASSERT_SIZE(Picture_00942eb8, 0x14);

class EEUIFMGStatusBox {
public:
    EEUIFMGStatusBox(UIForm *form);
    ~EEUIFMGStatusBox();

    void FUN_00654244(EEUnit *unit);            // the kinds of armor
    void FUN_006549c1(EEUnit *unit);            // shows a unit's, or NULL
    void FUN_006557a2();                        // the pictures behind it
    static void FUN_00655830();                 // makes the attributes' pictures
    static void FUN_00655c06();                 // lets go of them
    void FUN_00655c2f(EEUnit *unit);            // the armor's numbers
    void FUN_00655e96(EEUnit *unit);            // all numbers
    void FUN_00656cf2(EEComplexUnit *unit, U32 improvement);  // how many improvements of each are queued
    static S32 FUN_00656e5a();                  // reads the pictures again
#ifdef PORT
    EEUIFMGStatusBar *GetPowerBar(EEUnit *unit);  // where its power is shown (our name)
#endif
    // a number as "base+more": what is less than the base is part of it
    void FUN_00656f38(float base, float more, UWideString &text);

    void SetAttribute(U32 index, UIControl *attribute, UIControl *label)    // (our name)
    {
        mAttributes[index] = (EEUIFMGAttribute *)attribute;
        mLabels[index] = (UITextLabel *)label;
    }

    void SetSecondAttribute(U32 index, UIControl *attribute, UIControl *label)  // of the second column (our name)
    {
        mAttributes[kFirstColumnSize + index] = (EEUIFMGAttribute *)attribute;
        mLabels[kFirstColumnSize + index] = (UITextLabel *)label;
    }

    S32 mPlaces[kStatusCount];                  // 0  which of mAttributes each is, or -1
    EEUIFMGAttribute *mAttributes[kMaxAttributes];  // 38
    UITextLabel *mLabels[kMaxAttributes];       // 5c
    UIForm *mForm;                              // 80
    EEUIFMGStatusBar *mHitPoints;               // 84
    EEUIFMGStatusBar *mPower;                   // 88
    EEUICPortrait *mPortrait;                       // 8c
    UITextLabel *mName;                         // 90
    UITextLabel *mOwner;                        // 94
    UITextLabel *mUnknown98;                    // 98
    U32 mAttributeCount;                        // 9c  the name is the original's
    U32 mArmorAttributeCount;                   // a0  so is this: with those before them
    bool mUnknowna4;                            // a4
#ifdef PORT
    EEUIFMGStatusBar *mSmallPower;              // The Art of Conquest's (our names), or NULL: the power of who
    EEUIFMGStatusBar *mMiddlePower;             // has mPower for passengers; and of its archers with fire
#endif

    static Picture_00942eb8 DAT_00942eb8[kPictureCount];
};

ASSERT_SIZE(EEUIFMGStatusBox, 0xa8);

#endif
