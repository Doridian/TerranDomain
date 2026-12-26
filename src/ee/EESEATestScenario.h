// EESEATestScenario: tests the scenario that is being edited (from RTTI).
#ifndef EE_EESEATESTSCENARIO_H
#define EE_EESEATESTSCENARIO_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EESEATestScenario : public EEAction {
public:
    EESEATestScenario();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
};

ASSERT_SIZE(EESEATestScenario, 0xc);

#endif
