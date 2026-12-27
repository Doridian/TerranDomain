// EESEETestScenario: a button of the scenario editor to try the scenario (from RTTI).
#ifndef EE_EESEETESTSCENARIO_H
#define EE_EESEETESTSCENARIO_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EESEETestScenario : public UIEvent {
public:
    virtual ~EESEETestScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEETestScenario, 0xc);

#endif
