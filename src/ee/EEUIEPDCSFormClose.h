// EEUIEPDCSFormClose: the form for the civilization's points closes (from RTTI). It isn't decompiled yet:
// this is only what makes one.
#ifndef EE_EEUIEPDCSFORMCLOSE_H
#define EE_EEUIEPDCSFORMCLOSE_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EEUIEPDCSFormClose : public UIEvent {
public:
    virtual ~EEUIEPDCSFormClose() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPDCSFormClose, 0xc);

#endif
