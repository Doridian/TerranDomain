// EESEEQuickLoad: loads what was saved quickly (from RTTI).
#ifndef EE_EESEEQUICKLOAD_H
#define EE_EESEEQUICKLOAD_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"
#include "EESEAQuickSaveLoad.h"

class EESEEQuickLoad : public UIEvent {
public:
    EESEEQuickLoad(EESEAQuickSaveLoad &action);
    virtual ~EESEEQuickLoad() { mAction.Dereference(); }

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    EESEAQuickSaveLoad &mAction;                // c  (our name)
};

ASSERT_SIZE(EESEEQuickLoad, 0x10);

#endif
