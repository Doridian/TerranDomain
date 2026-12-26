// EEUIEMGPauseGame: the game is paused, or goes on (from RTTI). It isn't decompiled yet: this is only
// what makes one.
#ifndef EE_EEUIEMGPAUSEGAME_H
#define EE_EEUIEMGPAUSEGAME_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EEUIEMGPauseGame : public UIEvent {
public:
    virtual ~EEUIEMGPauseGame() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEMGPauseGame, 0xc);

#endif
