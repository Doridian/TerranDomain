// EEUIEPDCSFormClose: the form for the civilization's points closes (from RTTI).
#ifndef EE_EEUIEPDCSFORMCLOSE_H
#define EE_EEUIEPDCSFORMCLOSE_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EEUIEPDCSFormClose : public UIEvent {
public:
    virtual ~EEUIEPDCSFormClose() {}

    virtual S32 ProcessEvent(UIForm *, UIEntity *) { return 0; }
};

ASSERT_SIZE(EEUIEPDCSFormClose, 0xc);

#endif
