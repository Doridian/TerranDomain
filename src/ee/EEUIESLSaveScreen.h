// EEUIESLSaveScreen: opens the page to save a game or a scenario (from RTTI).
#ifndef EE_EEUIESLSAVESCREEN_H
#define EE_EEUIESLSAVESCREEN_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"
#include "../lle/UString.h"

class EEUIESLSaveScreen : public UIEvent {
public:
    EEUIESLSaveScreen(const UString &extension, const UString &directory)
        : mExtension(extension), mDirectory(directory) {}
    virtual ~EEUIESLSaveScreen() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);

private:
    UString mExtension;             // c  (these are our names)
    UString mDirectory;             // 1c
};

ASSERT_SIZE(EEUIESLSaveScreen, 0x2c);

#endif
