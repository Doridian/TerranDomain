// EESEELoadScenario: a button of the scenario editor to load a scenario or a saved game (from RTTI).
#ifndef EE_EESEELOADSCENARIO_H
#define EE_EESEELOADSCENARIO_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EESEELoadScenario : public UIEvent {
public:
    virtual ~EESEELoadScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEELoadScenario, 0xc);

#endif
