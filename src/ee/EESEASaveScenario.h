// EESEASaveScenario: opens the page to save the scenario (from RTTI).
#ifndef EE_EESEASAVESCENARIO_H
#define EE_EESEASAVESCENARIO_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EESEASaveScenario : public EEAction {
public:
    EESEASaveScenario();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
};

ASSERT_SIZE(EESEASaveScenario, 0xc);

#endif
