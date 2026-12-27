// EESEESaveScenario: a button of the scenario editor to save (from RTTI).
#ifndef EE_EESEESAVESCENARIO_H
#define EE_EESEESAVESCENARIO_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EESEESaveScenario : public UIEvent {
public:
    virtual ~EESEESaveScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEESaveScenario, 0xc);

#endif
