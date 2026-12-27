// The events of the form for games with others (from RTTI): what kind of game, its name or address, and WON's lobby.
#ifndef EE_EEUIEMULTIPLAYEREVENTS_H
#define EE_EEUIEMULTIPLAYEREVENTS_H

#include "../common/StaticAssert.h"
#include "../lle/TMTimer.h"
#include "../lle/UIEPolledEvent.h"
#include "../lle/UIEvent.h"

class EEUIEMSStartGame : public UIEvent {           // hosts, joins or signs in, but not twice in 3 s
public:
    EEUIEMSStartGame() { mTimer = new TMPoll(3000, kTimeMilliseconds, false); }
    virtual ~EEUIEMSStartGame() { delete mTimer; }

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    TMPoll *mTimer;                                 // c
};

ASSERT_SIZE(EEUIEMSStartGame, 0x10);

class EEUIEMSFormUpdate : public UIEPolledEvent {   // looks for games
public:
    EEUIEMSFormUpdate() : UIEPolledEvent(1) {}
    virtual ~EEUIEMSFormUpdate() {}

protected:
    virtual S32 ProcessPolledEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSFormUpdate, 0x10);

// The four kinds of game
class EEUIEMSJoinGame : public UIEvent {
public:
    virtual ~EEUIEMSJoinGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSJoinGame, 0xc);

class EEUIEMSHostGame : public UIEvent {
public:
    virtual ~EEUIEMSHostGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSHostGame, 0xc);

class EEUIEMSJoinByIP : public UIEvent {
public:
    virtual ~EEUIEMSJoinByIP() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSJoinByIP, 0xc);

class EEUIEMSPlaySierra : public UIEvent {
public:
    virtual ~EEUIEMSPlaySierra() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSPlaySierra, 0xc);

class EEUIEMSMainMenu : public UIEvent {
public:
    virtual ~EEUIEMSMainMenu() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSMainMenu, 0xc);

class EEUIEMSShowIP : public UIEvent {
public:
    virtual ~EEUIEMSShowIP() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSShowIP, 0xc);

class EEUIEMSCreateAccount : public UIEvent {
public:
    virtual ~EEUIEMSCreateAccount() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSCreateAccount, 0xc);

class EEUIEMSCloseMultiplayerScreen : public UIEvent {
public:
    virtual ~EEUIEMSCloseMultiplayerScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSCloseMultiplayerScreen, 0xc);

class EEUIEMSEmailMeMyPassword : public UIEvent {
public:
    virtual ~EEUIEMSEmailMeMyPassword() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMSEmailMeMyPassword, 0xc);

#endif
