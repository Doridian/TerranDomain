// EESEEChangeViewport: the scenario editor's form has gone or come back, and the world is
// shown in another place (from RTTI).
#ifndef EE_EESEECHANGEVIEWPORT_H
#define EE_EESEECHANGEVIEWPORT_H

#include "../common/StaticAssert.h"
#include "../lle/GERectangle.h"
#include "../lle/UIEvent.h"

class EESEEChangeViewport : public UIEvent {
public:
    EESEEChangeViewport(const GERectangle &world, bool isHidden) : mWorld(world), mIsHidden(isHidden) {}
    virtual ~EESEEChangeViewport() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    GERectangle mWorld;                         // c  (these are our names)
    bool mIsHidden;                             // 1c
};

ASSERT_SIZE(EESEEChangeViewport, 0x20);

#endif
