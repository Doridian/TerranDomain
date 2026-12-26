// EESEEQuickSave: saves the scenario quickly (from RTTI).
#ifndef EE_EESEEQUICKSAVE_H
#define EE_EESEEQUICKSAVE_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"
#include "EESEAQuickSaveLoad.h"

class EESEEQuickSave : public UIEvent {
public:
    EESEEQuickSave(EESEAQuickSaveLoad &action);
    virtual ~EESEEQuickSave() { mAction.Dereference(); }

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    EESEAQuickSaveLoad &mAction;                // c  (our name)
};

ASSERT_SIZE(EESEEQuickSave, 0x10);

#endif
