// EEUIFMGMainGroup: the main form's panel for the selected units, their numbers and buttons (from RTTI).
// "User Interface Thread\EEUIFMGMainGroup.cpp".
#ifndef EE_EEUIFMGMAINGROUP_H
#define EE_EEUIFMGMAINGROUP_H

#include "../lle/UIEvent.h"
#include "EEUIFMGGroup.h"

class EEUIFMGStatusBox;
class EEUIFMGStatusButton;
class EEUnit;

// What of the buttons is shown, EEUIFMGMainGroup::mUnknownc (our names)
enum {
    kButtonsNone = 0,
    kButtonsOrders = 1,             // only the nine orders
    kButtonsBuild = 2,              // only what it can build, and the way back
    kButtonsAll = 3,                // both
    kButtonsMarket = 4              // The Art of Conquest's: what it trades
};

class EEUIFMGMainGroup : public EEUIFMGGroup {
public:
    EEUIFMGMainGroup(EEUIFMainGame *form);
    virtual ~EEUIFMGMainGroup();
    virtual void Slot04();
    virtual void Slot08() {}
    virtual void Slot0c() {}
    virtual void Slot10();
    virtual bool Slot14();

    void FUN_00651818(EEUnit *unit);            // shows a unit, or NULL
    EEUnit *FUN_006518bb();                     // the one to show: the first of the selected that lives
    void FUN_0065191b(EEUIFMainGame *form);     // the form is open: finds its controls
    void FUN_00651a19(EEUnit *unit);            // the buttons of a unit
#ifdef PORT
    void ShowOrder(U32 order, U32 control);     // a button for it. aoc:006682ea
    void ShowConquestOrders(EEUnit *unit);      // The Art of Conquest's, that no class has of its own
    void EndTicker();
#endif
    void FUN_006522c6(EEUnit *unit);            // the orders of a temple or town center that wait: how long yet
    void FUN_0065241c(EEUnit *unit);            // its numbers, and how many of each it's building

    EEUIFMGStatusBox *mUnknown8;                  // 8  the numbers
    U32 mUnknownc;                              // c  which buttons
    S32 mHitPoints;                             // 10 the unit's as it was shown (our name)
    U32 mUnitID;                                // 14 (our name)
    U32 mUnknown18;                             // 18 1: the buttons to build are to be shown
    U32 mUnknown1c;                             // 1c the class's mUnknown598
    bool mHasUnit;                              // 20 (our name)
    bool mUnknown21;                            // 21 the buttons have changed
#ifdef PORT
    U32 mTicker = 0;                            // the effect of the market that is shown
#endif
};

#ifndef PORT
ASSERT_SIZE(EEUIFMGMainGroup, 0x24);
#endif

// a button's hot key goes down, or up
class EEUIEMGHotKeyStatusButton : public UIEvent {
public:
    EEUIEMGHotKeyStatusButton(EEUIFMGStatusButton *button, bool isDown) : mButton(button), mIsDown(isDown) {}
    virtual ~EEUIEMGHotKeyStatusButton() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    EEUIFMGStatusButton *mButton;               // c
    bool mIsDown;                               // 10
};

ASSERT_SIZE(EEUIEMGHotKeyStatusButton, 0x14);

#endif
