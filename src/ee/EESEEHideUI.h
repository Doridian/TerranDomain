// EESEEHideUI: hides the scenario editor's form (from RTTI).
#ifndef EE_EESEEHIDEUI_H
#define EE_EESEEHIDEUI_H

#include "../common/StaticAssert.h"
#include "../lle/GERectangle.h"
#include "../lle/UIEvent.h"

class EESEEHideUI : public UIEvent {
public:
    EESEEHideUI();
    virtual ~EESEEHideUI() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

    void FUN_0056d361(const GERectangle &shown, const GERectangle &hidden)  // where the world is
    {
        mUnknownc = shown;
        mUnknown1c = hidden;
    }

private:
    GERectangle mUnknownc;                      // c
    GERectangle mUnknown1c;                     // 1c
};

ASSERT_SIZE(EESEEHideUI, 0x2c);

#endif
