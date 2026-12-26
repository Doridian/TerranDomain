// EEAPlayerEvent: the camera goes to the last event, and then to those before (from RTTI).
#ifndef EE_EEAPLAYEREVENT_H
#define EE_EEAPLAYEREVENT_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EEAPlayerEvent : public EEAction {
public:
    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
};

ASSERT_SIZE(EEAPlayerEvent, 0xc);

#endif
