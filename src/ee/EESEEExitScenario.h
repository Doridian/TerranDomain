// EESEEExitScenario: a button to leave the scenario editor, which asks whether to save (from RTTI).
#ifndef EE_EESEEEXITSCENARIO_H
#define EE_EESEEEXITSCENARIO_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EESEEExitScenario : public UIEvent {
public:
    virtual ~EESEEExitScenario() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEExitScenario, 0xc);

// the answers of its message box
void FUN_0059f520(UPTR);                         // no: leaves the editor
void FUN_0059f5a0(UPTR);                         // yes: saves, and leaves it then

#endif
