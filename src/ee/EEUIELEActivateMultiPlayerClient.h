// EEUIELEActivateMultiPlayerClient: the lobby opens, for one who joins (from
// RTTI). What it does isn't written yet.
#ifndef EE_EEUIELEACTIVATEMULTIPLAYERCLIENT_H
#define EE_EEUIELEACTIVATEMULTIPLAYERCLIENT_H

#include "../lle/UIEvent.h"

class EEUIELEActivateMultiPlayerClient : public UIEvent {
public:
    virtual ~EEUIELEActivateMultiPlayerClient() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIELEActivateMultiPlayerClient, 0xc);

#endif
