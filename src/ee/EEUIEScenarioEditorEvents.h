// Events of the scenario editor's form: its list of players and its hot keys (from RTTI).
#ifndef EE_EEUIESCENARIOEDITOREVENTS_H
#define EE_EEUIESCENARIOEDITOREVENTS_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

// Another player is chosen, whose units the next ones will be
class EEUIENewPlayer : public UIEvent {
public:
    virtual ~EEUIENewPlayer() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIENewPlayer, 0xc);

// The camera is turned as it was at first
class EEUIEReturnToHomeRotation : public UIEvent {
public:
    virtual ~EEUIEReturnToHomeRotation() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEReturnToHomeRotation, 0xc);

// The scenario's triggers with all that belongs to them go to a file, and as a text to another,
// which also lists what no trigger uses
class EEUIESaveScenarioTriggersOnly : public UIEvent {
public:
    virtual ~EEUIESaveScenarioTriggersOnly() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIESaveScenarioTriggersOnly, 0xc);

// They come back from there, into any scenario
class EEUIELoadScenarioTriggersOnly : public UIEvent {
public:
    virtual ~EEUIELoadScenarioTriggersOnly() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELoadScenarioTriggersOnly, 0xc);

// The form to make a civilization opens
class EEUIEOpenCivBuilder : public UIEvent {
public:
    virtual ~EEUIEOpenCivBuilder() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEOpenCivBuilder, 0xc);

#endif
