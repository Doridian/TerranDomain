// EEUIFMainGame: the form of the game itself (from RTTI): the world with the panels around it. What the
// mouse and the keyboard do depends on its mode. Part of it isn't decompiled yet.
#ifndef EE_EEUIFMAINGAME_H
#define EE_EEUIFMAINGAME_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GERhombus.h"
#include "../lle/UIForm.h"
#include "../lle/UWideString.h"
#include "EEUIBuildGate.h"

#include <vector>

class EEABuild;
class EEACalamity;
class EEALasso;
class EEAMouseClick;
class EEAScroll;
class EECalamityClass;
class EEComplexUnit;
class EESMDialogMessage;
class EEUIFMainGame;
class EEUIFMGGroup;
class EEUnit;
class EEUnitClass;
class GEColor;
class TMPoll;
class TSCriticalSection;
class UIBackground;
class UIEvent;

// What the main form does with the mouse, mUnknown5c0. The names are ours, from what each does. Those of
// the airports' orders are the numbers that EEMSetAirportCommand has
enum {
    kModeUsual = 0,                 // selects and gives orders
    kModeBuild = 1,
    kModeRallyPoint = 2,
    kModeUnload = 3,                // where a transport unloads
    kModeCamera = 4,                // a click has the camera look around
    kModeCalamity = 5,
    kModeWall = 6,
    kModeGarrison = 7,
    kModeAirport8 = 8,
    kModeAirport9 = 9,
    kModeAirport10 = 10,
    kModeGate = 11,
    kModeAirport12 = 12,
    kModeAirport13 = 13,
    kModeAirport14 = 14,
    kModeAirport15 = 15,
    kModeHeal = 16,
    kModeCinematic = 17,
    kModeFlare = 18,
    kModeAttackGround = 19,
#ifdef PORT                         // The Art of Conquest's
    kModeParatroopers = 20,
    kModeConvert = 21,              // whom
#endif
    kNumModes
};

// What the pointer looks like, RTSMouse::mPointer; the names are ours, from where it's set
enum {
    kPointerUsual = 0,
    kPointerAttack = 1,
    kPointerCantAttack = 2,
    kPointerTooClose = 3,           // to attack the ground there
    kPointerLoad = 4,               // into it, or it into them
    kPointerRepair = 5,
    kPointerAttackGround = 7,
    kPointerConvert = 10,
    kPointerGarrison = 11,
    kPointerCalamity = 13,
    kPointerCalamityNotThere = 14,
    kPointerPlace = 15,
    kPointerConvertNot = 16,
    kPointerCalamityTooFar = 17,
    kPointerHeal = 18,
    kPointerHealNot = 19,
    kPointer20 = 20,
    kPointerFlare = 22
};

// Makes units for testing, or clones or removes them, with the lists of the form for that (its name
// isn't known)
class Class_0064c3a1 {
public:
    Class_0064c3a1(EEUIFMainGame *form);
    ~Class_0064c3a1() {}
    void FUN_005248d4();                        // does nothing
    void FUN_006048ab(const GE2DPoint &point);  // empty
    void FUN_0064c561(const GE2DPoint &point);  // makes one there, with shift or control held
    void FUN_0064c6e0();                        // fills the list
    void FUN_0064c74d();
    void FUN_0064c7a3(const GE2DPoint &mouse);  // in each round
    U32 FUN_0064c866();                         // which is chosen

    std::vector<UWideString> mNames;            // 0  sorted
    std::vector<U32> mClasses;                  // 10 the same
    EEUIFMainGame *mForm;                       // 20
    U32 mState;                                 // 24 1: makes them, 0: nothing
    S32 mUnknown28;                             // 28 -1
};

ASSERT_SIZE(Class_0064c3a1, 0x2c);

// The parts that the panel can show, EEUIFMainGame::mGroups; the names are their classes'
enum {
    kGroupMain = 0,
    kGroupStatistics = 1,
    kGroupChat = 2,
    kGroupDiplomacy = 3,
    kGroupOptions = 4,
    kGroupCivBuilder = 5,
    kNumGroups
};

typedef bool (*EEUIKeyboardHandler)(EEUIFMainGame *form);       // true: the hot keys aren't looked at
typedef S32 (*EEUIMouseHandler)(const GE2DPoint &mouse, EEUIFMainGame *form);

class EEUIFMainGame : public UIForm {
public:
    EEUIFMainGame(UIManager *manager, const UIDbDataForms &data);
    virtual ~EEUIFMainGame();
    virtual void Activate();
#ifdef PORT
    void FollowSize();                              // after the picture has got another size
#endif
    virtual void Deactivate();
    virtual S32 UpdateKeyboard();
    virtual S32 UpdateMouse();

protected:
    virtual void Close();
    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual void Open();

public:
    void FUN_005248d4();                        // does nothing
    // shows what someone says for a time in milliseconds
    void FUN_0064dd8d(const GEColor &color, const UWideString &name, const UWideString &text, U32 time);
    void FUN_0064df0a(const GE2DPoint &point, S32 direction);           // orders a gate
    void FUN_0064df20(const GE2DPoint &start, const GE2DPoint &end);    // and a wall
    void FUN_0064df36(bool isShown);            // the panels are as the player's epoch has them, or without pictures
    void FUN_0064e0a8(const UWideString &epoch);
    void FUN_0064e5fe(U32 group);               // makes one of mGroups
    void FUN_0064e6ea(const GEColor &color, const UWideString &name, const UWideString &text, U32 time, U32 kind);
    void FUN_0064e711(const EESMDialogMessage *message);
    void FUN_0064e9ad(U32 group);               // shows another group of the form's controls
    void FUN_0064ea61();                        // the bars of a cutscene are gone
    void FUN_0064eb02(bool isPaused);           // the line that says so
    bool FUN_0064edc6(const GE2DPoint &mouse);  // chooses the pointer; whether the mouse is in the view
    S32 FUN_0064eb64(EEUnit *unit, U32 flags, bool isHidden);               // the pointer over a unit, 0 for the usual one:
    S32 FUN_0064ec5f(EEUnit *unit, U32 flags, U32 selected, bool isHidden); // by what the selected units can do.
    S32 FUN_0064f128(EEUnit *unit, U32 flags, U32 selected, bool isHidden); // flags are EEUnitClass::mUnknown4dc's
    S32 FUN_0064f1e0(EEUnit *unit, U32 flags, bool isHidden);
    S32 FUN_0064f232(EEUnit *unit, U32 flags, U32 selected, bool isHidden);
    void FUN_0064f3c7(const UWideString &text, S32 line);   // changes one of mUnknown1a0
    S32 FUN_0064f69a(U32 major, U32 minor, FSFile &file);   // loads its part of a game
    S32 FUN_0064f6e0(U32 major, U32 minor, FSFile &file);   // saves it
    void FUN_0064f72a(U32 unitID, S32 technology);          // the player chooses a place for a building
    void FUN_0064f86c(S32 technology);          // for a gate
    void FUN_0064f92a(S32 technology);          // for a wall
    void FUN_0064f9c3(S32 technology);          // for a calamity
    void FUN_0064fb04(U32 height);              // moves the lines of what is said down
    void FUN_0064fb30();                        // whom to heal
    void FUN_0064fbb3(U32 keys);                // which hot keys work
    void FUN_0065029e();                        // the pointer, by what is under it
    void FUN_0064f67d();                        // the game is paused
    void FUN_0064f70d();                        // and goes on
    void FUN_0064fc01(U32 mode);                // changes mUnknown5c0
    void FUN_0064fc73();                        // and they come
    void FUN_0064fcfb();                        // the text of a scenario goes
    void FUN_0064fd4e();                        // shows the player's numbers, five times a second
    void FUN_00650480();                        // the buttons of the saved groups
    void FUN_006504c2();                        // shows the selected units

    UWideString mUnknown1a0[36];                // 1a0
    GE3DPoint mUnknown470;                      // 470
    GERhombus mUnknown47c;                      // 47c
    EEUIBuildWall mWall;                        // 494
    EEUIBuildGate mGate;                        // 4b4
    UIBackground *mUnknown4d4;                  // 4d4
    UIEvent *mWheelZoom;                        // 4d8 an EEUIEWheelZoom
    UIEvent *mGrabScroll;                       // 4dc an EEUIEGrabScroll
    unsigned char mUnknown4e0[4];
    TSCriticalSection *mErrorCriticalSection;   // 4e4 the original's name, from an assertion
    Class_0064c3a1 *mUnknown4e8;                // 4e8
    EEUIFMGGroup *mGroups[kNumGroups];          // 4ec what the panel can show (our name)
    TMPoll *mUnknown504;                        // 504
    EEAScroll *mScroll;                         // 508
    EEAMouseClick *mClick;                      // 50c
    EEALasso *mLasso;                           // 510
    EEABuild *mBuild;                           // 514
    EEACalamity *mCalamity;                     // 518
    unsigned char mUnknown51c[4];
    EEUIKeyboardHandler mKeyboardHandlers[kNumModes];   // 520 by mode
    EEUIMouseHandler mMouseHandlers[kNumModes];         // 570
    U32 mUnknown5c0;                            // 5c0 its mode
    S32 mUnknown5c4;                            // 5c4 the graphic of the panels, by the epoch, or -1
    U32 mUnknown5c8;                            // 5c8
    U32 mUnknown5cc;                            // 5cc the group of buttons that is shown, 0 for none
    U32 mUnknown5d0;                            // 5d0
    U32 mUnknown5d4;                            // 5d4
    U32 mUnknown5d8;                            // 5d8
    unsigned char mUnknown5dc;
    bool mUnknown5dd;                           // 5dd one of the lines has changed
    bool mUnknown5de;                           // 5de the player is choosing a place or a unit, or a cinematic is on
    bool mUnknown5df;                           // 5df it's to be filled anew
    bool mUnknown5e0;                           // 5e0
    unsigned char mUnknown5e1;
    bool mUnknown5e2;                           // 5e2
    bool mUnknown5e3;                           // 5e3 its button for the civilization blinks
};

ASSERT_SIZE(EEUIFMainGame, 0x5e4);

// the modes' handlers
S32 FUN_004f43a5(const GE2DPoint &mouse, EEUIFMainGame *form);  // does nothing
S32 FUN_006589ae(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_006589c3(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_006589d8(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_006589ed(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658a02(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658a17(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658a2c(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658a41(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658c60(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658e77(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658ead(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658ee3(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00658fc2(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_006591fc(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00659391(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_006594e7(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_00659656(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_006597ff(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 FUN_006599af(const GE2DPoint &mouse, EEUIFMainGame *form);
#ifdef PORT
S32 ParatroopersMouse(const GE2DPoint &mouse, EEUIFMainGame *form);
S32 ConvertMouse(const GE2DPoint &mouse, EEUIFMainGame *form);
#endif
bool FUN_00651420(EEUIFMainGame *form);         // always false
bool CameraKeyboard(EEUIFMainGame *form);       // the same for kModeCamera (our name): the linker folds them
bool FUN_00659a3b(EEUIFMainGame *form);         // of a cinematic: the only keys then

#endif
