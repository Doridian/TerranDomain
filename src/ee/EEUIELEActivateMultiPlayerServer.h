// EEUIELEActivateMultiPlayerServer: the lobby opens, for the one who hosts (from
// RTTI). What it does isn't written yet.
#ifndef EE_EEUIELEACTIVATEMULTIPLAYERSERVER_H
#define EE_EEUIELEACTIVATEMULTIPLAYERSERVER_H

#include "../lle/UIEvent.h"

class EEUIELEActivateMultiPlayerServer : public UIEvent {
public:
    virtual ~EEUIELEActivateMultiPlayerServer() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEActivateMultiPlayerServer, 0xc);

#endif
