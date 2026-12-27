// The events of the forms of WON's lobby (all from RTTI). Its servers are gone, so the player never sees more than the
// first of them. EEUIEWNCUAOpenScreen and EEUIEWNSSOpenScreen have files of their own, for those who make them.
#ifndef EE_EEUIEWONNETEVENTS_H
#define EE_EEUIEWONNETEVENTS_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

// --- a room's games and who is there ---------------------------------------------

class EEUIEWNAGUpdateForm : public UIEvent {
public:
    virtual ~EEUIEWNAGUpdateForm() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGUpdateForm, 0xc);

class EEUIEWNAGSendChat : public UIEvent {
public:
    virtual ~EEUIEWNAGSendChat() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGSendChat, 0xc);

class EEUIEWNAGCloseForm : public UIEvent {
public:
    virtual ~EEUIEWNAGCloseForm() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGCloseForm, 0xc);

class EEUIEWNAGDeactivateForm : public UIEvent {
public:
    virtual ~EEUIEWNAGDeactivateForm() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGDeactivateForm, 0xc);

class EEUIEWNAGActivateForm : public UIEvent {
public:
    virtual ~EEUIEWNAGActivateForm() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGActivateForm, 0xc);

class EEUIEWNAGClickGameFilter : public UIEvent {
public:
    virtual ~EEUIEWNAGClickGameFilter() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGClickGameFilter, 0xc);

class EEUIEWNAGCheckPassword : public UIEvent {
public:
    virtual ~EEUIEWNAGCheckPassword() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGCheckPassword, 0xc);

class EEUIEWNAGDoubleclickUser : public UIEvent {
public:
    virtual ~EEUIEWNAGDoubleclickUser() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGDoubleclickUser, 0xc);

class EEUIEWNAGHostOrJoinGame : public UIEvent {
public:
    virtual ~EEUIEWNAGHostOrJoinGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGHostOrJoinGame, 0xc);

class EEUIEWNAGToggleJoinScreen : public UIEvent {
public:
    virtual ~EEUIEWNAGToggleJoinScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGToggleJoinScreen, 0xc);

class EEUIEWNAGToggleHostScreen : public UIEvent {
public:
    virtual ~EEUIEWNAGToggleHostScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGToggleHostScreen, 0xc);

class EEUIEWNAGBack : public UIEvent {
public:
    virtual ~EEUIEWNAGBack() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGBack, 0xc);

class EEUIEWNAGOpenScreen : public UIEvent {
public:
    virtual ~EEUIEWNAGOpenScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAGOpenScreen, 0xc);

// --- the lobby's rooms -----------------------------------------------------------

class EEUIEWNARUpdateForm : public UIEvent {
public:
    virtual ~EEUIEWNARUpdateForm() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNARUpdateForm, 0xc);

class EEUIEWNARClickUpdateAccount : public UIEvent {
public:
    virtual ~EEUIEWNARClickUpdateAccount() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNARClickUpdateAccount, 0xc);

class EEUIEWNARDeactivateForm : public UIEvent {
public:
    virtual ~EEUIEWNARDeactivateForm() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNARDeactivateForm, 0xc);

class EEUIEWNARActivateForm : public UIEvent {
public:
    virtual ~EEUIEWNARActivateForm() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNARActivateForm, 0xc);

class EEUIEWNARDoubleClickRoom : public UIEvent {
public:
    virtual ~EEUIEWNARDoubleClickRoom() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNARDoubleClickRoom, 0xc);

class EEUIEWNARJoinRoom : public UIEvent {
public:
    virtual ~EEUIEWNARJoinRoom() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNARJoinRoom, 0xc);

class EEUIEWNARBack : public UIEvent {
public:
    virtual ~EEUIEWNARBack() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNARBack, 0xc);

class EEUIEWNAROpenScreen : public UIEvent {
public:
    virtual ~EEUIEWNAROpenScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNAROpenScreen, 0xc);

// --- a new account ---------------------------------------------------------------

class EEUIEWNCUASubmit : public UIEvent {
public:
    virtual ~EEUIEWNCUASubmit() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNCUASubmit, 0xc);

class EEUIEWNCUACancel : public UIEvent {
public:
    virtual ~EEUIEWNCUACancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNCUACancel, 0xc);

// --- changing the account --------------------------------------------------------

class EEUIEWNMUASubmit : public UIEvent {
public:
    virtual ~EEUIEWNMUASubmit() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNMUASubmit, 0xc);

class EEUIEWNMUACancel : public UIEvent {
public:
    virtual ~EEUIEWNMUACancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNMUACancel, 0xc);

class EEUIEWNMUAOpenScreen : public UIEvent {
public:
    virtual ~EEUIEWNMUAOpenScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNMUAOpenScreen, 0xc);

// --- the choice of a server ------------------------------------------------------

class EEUIEWNSSOk : public UIEvent {
public:
    virtual ~EEUIEWNSSOk() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNSSOk, 0xc);

class EEUIEWNSSCancel : public UIEvent {
public:
    virtual ~EEUIEWNSSCancel() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEWNSSCancel, 0xc);

#endif
