// EESEAQuickSaveScenario: has the page keep its data, and saves then (from RTTI).
#ifndef EE_EESEAQUICKSAVESCENARIO_H
#define EE_EESEAQUICKSAVESCENARIO_H

#include "../common/StaticAssert.h"
#include "EEAction.h"
#include "EEAQuickSaveLoad.h"

class EESEAQuickSaveScenario : public EEAction {
public:
    EESEAQuickSaveScenario(EEAQuickSaveLoad &action);
    virtual ~EESEAQuickSaveScenario() { mAction.Dereference(); }

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

private:
    EEAQuickSaveLoad &mAction;                  // c  (our name)
};

ASSERT_SIZE(EESEAQuickSaveScenario, 0x10);

#endif
