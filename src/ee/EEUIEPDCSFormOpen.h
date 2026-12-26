// EEUIEPDCSFormOpen: the form for the civilization's points opens (from RTTI). It isn't decompiled yet:
// this is only what makes one.
#ifndef EE_EEUIEPDCSFORMOPEN_H
#define EE_EEUIEPDCSFORMOPEN_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EEUIEPDCSFormOpen : public UIEvent {
public:
    virtual ~EEUIEPDCSFormOpen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEPDCSFormOpen, 0xc);

#endif
