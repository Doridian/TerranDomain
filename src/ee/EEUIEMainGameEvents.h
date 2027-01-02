// What the keys and the mouse do in a game: the events that the main form ties to them (docs/GAMECODE.md
// "Hot keys"). From RTTI; "UI Events\EEUIEMainGameEvents.cpp" has the EEUIEMG*. The code of the
// EEUIEHK* and of the camera's is in EEUIEHotKeyEvents.cpp and EEUIECameraEvents.cpp.
#ifndef EE_EEUIEMAINGAMEEVENTS_H
#define EE_EEUIEMAINGAMEEVENTS_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

// the pointer stays where it is
class EEUIEDisableMouseMove : public UIEvent {
public:
    virtual ~EEUIEDisableMouseMove() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEDisableMouseMove, 0xc);

// and moves again
class EEUIEEnableMouseMove : public UIEvent {
public:
    virtual ~EEUIEEnableMouseMove() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEEnableMouseMove, 0xc);

// the camera moves with the mouse while its middle button is held
class EEUIEGrabScroll : public UIEvent {
public:
    EEUIEGrabScroll()
    {
        mUnknownc = NULL;
        mUnknown10 = false;
    }
    virtual ~EEUIEGrabScroll()
    {
        if (mUnknownc != NULL)
            mUnknownc->Dereference();
    }

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    UIEvent *mUnknownc; // c the form's event for the mouse, meanwhile
    bool mUnknown10;    // 10
};

ASSERT_SIZE(EEUIEGrabScroll, 0x14);

// the selected units join a saved group
class EEUIEHKAddSelectionToGroup : public UIEvent {
public:
    EEUIEHKAddSelectionToGroup(U32 group) : mGroup(group) {}
    virtual ~EEUIEHKAddSelectionToGroup() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mGroup;  // c
};

ASSERT_SIZE(EEUIEHKAddSelectionToGroup, 0x10);

// the selected units are saved as a group
class EEUIEHKCreateGroup : public UIEvent {
public:
    EEUIEHKCreateGroup(U32 group) : mGroup(group) {}
    virtual ~EEUIEHKCreateGroup() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mGroup;  // c
};

ASSERT_SIZE(EEUIEHKCreateGroup, 0x10);

// to the last thing that happened, EEAPlayerEvent
class EEUIEHKPlayerEvent : public UIEvent {
public:
    virtual ~EEUIEHKPlayerEvent() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEHKPlayerEvent, 0xc);

// a saved group is selected
class EEUIEHKSelectGroup : public UIEvent {
public:
    EEUIEHKSelectGroup(U32 group, bool unknown10);
    virtual ~EEUIEHKSelectGroup();

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mGroup;         // c
    bool mUnknown10;    // 10
};

ASSERT_SIZE(EEUIEHKSelectGroup, 0x14);

// the next unit of a class, or with some others all of a kind; with shift it is added
class EEUIEHKUnitSelection : public UIEvent {
public:
    EEUIEHKUnitSelection(U32 unitClass, bool isCitizen, bool isIdle)
        : mUnitClass(unitClass), mUnknown10(isCitizen), mUnknown11(isIdle) {}
    virtual ~EEUIEHKUnitSelection() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mUnitClass;     // c  the row of dbobjects
    bool mUnknown10;    // 10 citizens that have nothing to do
    bool mUnknown11;    // 11 other units that have nothing to do
};

ASSERT_SIZE(EEUIEHKUnitSelection, 0x14);

// the camera goes nearer or farther with a key
class EEUIEHotKeyZoom : public UIEvent {
public:
    EEUIEHotKeyZoom(U32 direction) { mDirection = direction; }
    virtual ~EEUIEHotKeyZoom() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mDirection;  // c 0: nearer (our name)
};

ASSERT_SIZE(EEUIEHotKeyZoom, 0x10);

// the camera moves with a key
class EEUIEKeyboardScroll : public UIEvent {
public:
    EEUIEKeyboardScroll(U32 direction) : mDirection(direction) {}
    virtual ~EEUIEKeyboardScroll() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mDirection;  // c 0: up, 1: down, 2: left, 3: right (our name)
};

ASSERT_SIZE(EEUIEKeyboardScroll, 0x10);

// not known yet
class EEUIEMGAttackPlayer : public UIEvent {
public:
    EEUIEMGAttackPlayer(U32 player, bool unknown10) : mPlayer(player), mUnknown10(unknown10) {}
    virtual ~EEUIEMGAttackPlayer() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mPlayer;        // c (our name)
    bool mUnknown10;    // 10
};

ASSERT_SIZE(EEUIEMGAttackPlayer, 0x14);

// the main form has its usual mode again
class EEUIEMGCancelUIMode : public UIEvent {
public:
    virtual ~EEUIEMGCancelUIMode() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGCancelUIMode, 0xc);

// the same, with Escape
class EEUIEMGCancelUpdateState : public UIEvent {
public:
    virtual ~EEUIEMGCancelUpdateState() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGCancelUpdateState, 0xc);

// a game of one player is slower or faster
class EEUIEMGChangeGameSpeed : public UIEvent {
public:
    EEUIEMGChangeGameSpeed(bool isFaster) : mIsFaster(isFaster) {}
    virtual ~EEUIEMGChangeGameSpeed() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    bool mIsFaster;  // c (our name)
};

ASSERT_SIZE(EEUIEMGChangeGameSpeed, 0x10);

// opens the line to write to others
class EEUIEMGDisplayChat : public UIEvent {
public:
    virtual ~EEUIEMGDisplayChat() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGDisplayChat, 0xc);

// opens the menu
class EEUIEMGDisplayOptions : public UIEvent {
public:
    virtual ~EEUIEMGDisplayOptions() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGDisplayOptions, 0xc);

// from a game that the editor started, back to it
class EEUIEMGEnterScenarioEditor : public UIEvent {
public:
    virtual ~EEUIEMGEnterScenarioEditor() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGEnterScenarioEditor, 0xc);

// orders are queued
class EEUIEMGEnterShiftMode : public UIEvent {
public:
    virtual ~EEUIEMGEnterShiftMode() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGEnterShiftMode, 0xc);

// and no longer
class EEUIEMGExitShiftMode : public UIEvent {
public:
    virtual ~EEUIEMGExitShiftMode() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGExitShiftMode, 0xc);

// the player chooses where he sends a flare
class EEUIEMGFlareMode : public UIEvent {
public:
    virtual ~EEUIEMGFlareMode() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGFlareMode, 0xc);

// the camera follows the selected unit
class EEUIEMGFollowUnit : public UIEvent {
public:
    EEUIEMGFollowUnit(bool unknownc) : mUnknownc(unknownc) {}
    virtual ~EEUIEMGFollowUnit() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    bool mUnknownc;  // c
};

ASSERT_SIZE(EEUIEMGFollowUnit, 0x10);

// saves or loads a game
class EEUIEMGInGameLoadAndSave : public UIEvent {
public:
    EEUIEMGInGameLoadAndSave(U32 kind) : mKind(kind) {}
    virtual ~EEUIEMGInGameLoadAndSave() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mKind;  // c 0: saves quickly, 1: loads that, 2: (our name)
};

ASSERT_SIZE(EEUIEMGInGameLoadAndSave, 0x10);

// the selected units die
class EEUIEMGKillUnits : public UIEvent {
public:
    EEUIEMGKillUnits(bool unknownc) : mUnknownc(unknownc) {}
    virtual ~EEUIEMGKillUnits() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    bool mUnknownc;  // c
};

ASSERT_SIZE(EEUIEMGKillUnits, 0x10);

// the last messages show again
class EEUIEMGShowPreviousMessages : public UIEvent {
public:
    virtual ~EEUIEMGShowPreviousMessages() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGShowPreviousMessages, 0xc);

// the speed and the time, then the frames in a second, then nothing
class EEUIEMGToggleGameClock : public UIEvent {
public:
    virtual ~EEUIEMGToggleGameClock() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGToggleGameClock, 0xc);

// the camera sees all at one scale, or in perspective
class EEUIEMGTogglePerspective : public UIEvent {
public:
    virtual ~EEUIEMGTogglePerspective() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGTogglePerspective, 0xc);

// units behind others show through
class EEUIEMGToggleShowHiddenUnits : public UIEvent {
public:
    virtual ~EEUIEMGToggleShowHiddenUnits() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGToggleShowHiddenUnits, 0xc);

// how the selected units behave: EEMSetUnitBehavior
class EEUIEMGUnitBehavior : public UIEvent {
public:
    EEUIEMGUnitBehavior(U32 behavior) { mBehavior = behavior; }
    virtual ~EEUIEMGUnitBehavior() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mBehavior;  // c (our name)
};

ASSERT_SIZE(EEUIEMGUnitBehavior, 0x10);

// the camera turns with the mouse
class EEUIERotateCamera : public UIEvent {
public:
    virtual ~EEUIERotateCamera() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIERotateCamera, 0xc);

// and another way of turning it, for the scenario editor, which no key does
class EEUIERevolveCamera : public UIEvent {
public:
    virtual ~EEUIERevolveCamera() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIERevolveCamera, 0xc);

// the next plane of a kind, the nearest to the middle of the view
#ifdef PORT
enum { kAircraftSpaceFighter = 4, kAircraftPlanetaryFighter = 5 };     // The Art of Conquest's (our names)
#endif
class EEUIESelectClosestAircraft : public UIEvent {
public:
    EEUIESelectClosestAircraft(U32 kind) { mKind = kind; }
    virtual ~EEUIESelectClosestAircraft() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mKind;  // c (our name)
};

ASSERT_SIZE(EEUIESelectClosestAircraft, 0x10);

// the camera goes nearer or farther with the wheel
class EEUIEWheelZoom : public UIEvent {
public:
    virtual ~EEUIEWheelZoom() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWheelZoom, 0xc);

// the statistics in a game
class EEUIEMGDisplayStatistics : public UIEvent {
public:
    virtual ~EEUIEMGDisplayStatistics() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGDisplayStatistics, 0xc);

// the diplomacy
class EEUIEMGDisplayDiplomacy : public UIEvent {
public:
    virtual ~EEUIEMGDisplayDiplomacy() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGDisplayDiplomacy, 0xc);

// a unit is chosen in the lists of Class_0064c3a1
class EEUIELoadUnit : public UIEvent {
public:
    virtual ~EEUIELoadUnit() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELoadUnit, 0xc);

class EEUIEMGIncrementRallyTimer : public UIEvent {
public:
    EEUIEMGIncrementRallyTimer(unsigned char kind) { mKind = kind; }
    virtual ~EEUIEMGIncrementRallyTimer() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    unsigned char mKind;        // c  1 to 3 (our name)
};

ASSERT_SIZE(EEUIEMGIncrementRallyTimer, 0x10);

// what a scenario says goes
class EEUIEMGEndScenarioDialog : public UIEvent {
public:
    virtual ~EEUIEMGEndScenarioDialog() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGEndScenarioDialog, 0xc);

// the civilization builder
class EEUIEMGDisplayCivBuilder : public UIEvent {
public:
    virtual ~EEUIEMGDisplayCivBuilder() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGDisplayCivBuilder, 0xc);

// the introduction of the scenario
class EEUIEMGDisplayScenarioIntro : public UIEvent {
public:
    virtual ~EEUIEMGDisplayScenarioIntro() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGDisplayScenarioIntro, 0xc);

// the selected units take another formation
class EEUIEFormationChange : public UIEvent {
public:
    EEUIEFormationChange(U32 formation) { mFormation = formation; }
    virtual ~EEUIEFormationChange() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    U32 mFormation;             // c  0 to 7 (our name)
};

ASSERT_SIZE(EEUIEFormationChange, 0x10);

#endif
