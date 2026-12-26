// EEUIEElevationTool: another tool of the scenario editor's page for the elevation is chosen (from RTTI).
#ifndef EE_EEUIEELEVATIONTOOL_H
#define EE_EEUIEELEVATIONTOOL_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EEUIEElevationTool : public UIEvent {
public:
    virtual ~EEUIEElevationTool() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEElevationTool, 0xc);

#endif
