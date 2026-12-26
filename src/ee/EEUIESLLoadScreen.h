// EEUIESLLoadScreen: opens the page to load a game or a scenario (from RTTI).
#ifndef EE_EEUIESLLOADSCREEN_H
#define EE_EEUIESLLOADSCREEN_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"
#include "../lle/UString.h"

class EEUIESLLoadScreen : public UIEvent {
public:
    EEUIESLLoadScreen(const UString &extension, const UString &directory);
    virtual ~EEUIESLLoadScreen();

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    UString mExtension;                         // c  (these are our names)
    UString mDirectory;                         // 1c
};

ASSERT_SIZE(EEUIESLLoadScreen, 0x2c);

#endif
