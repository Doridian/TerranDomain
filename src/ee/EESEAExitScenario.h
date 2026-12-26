// EESEAExitScenario: leaves the scenario editor for the menu (from RTTI).
#ifndef EE_EESEAEXITSCENARIO_H
#define EE_EESEAEXITSCENARIO_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EESEAExitScenario : public EEAction {
public:
    EESEAExitScenario();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
};

ASSERT_SIZE(EESEAExitScenario, 0xc);

#endif
