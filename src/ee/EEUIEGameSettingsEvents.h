// The form with the game's settings (form 5), and the events of its button Ok, which depend on where it was opened.
// The other events of it are in EEUIEvents.h
#ifndef EE_EEUIEGAMESETTINGSEVENTS_H
#define EE_EEUIEGAMESETTINGSEVENTS_H

#include "../common/StaticAssert.h"
#include "../lle/GEScreen.h"
#include "../lle/UIEvent.h"
#include "../lle/UWideString.h"

#include <vector>

// starts the graphics again if that's needed (all from RTTI)
class EEUIEGSEInGameOk : public UIEvent {
public:
    virtual ~EEUIEGSEInGameOk() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEInGameOk, 0xc);

class EEUIEGSEOutOfGameOk : public UIEvent {
public:
    virtual ~EEUIEGSEOutOfGameOk() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EEUIEGSEOutOfGameOk, 0xc);

// What can be chosen for the graphics, collected at the program's start (all our names)
struct EEVideoModeChoice {
    UWideString mName;
    GEVideoMode mMode;                          // 14
    U32 mIndex;                                 // 28 the screen's number for it
};

ASSERT_SIZE(EEVideoModeChoice, 0x2c);

struct EEScreenChoice {
    UWideString mName;
    std::vector<EEVideoModeChoice> mModes;      // 14
    U32 mIndex;                                 // 24
};

ASSERT_SIZE(EEScreenChoice, 0x28);

struct EERasterizerChoice {
    UWideString mName;
    std::vector<EEScreenChoice> mScreens;       // 14
    U32 mIndex;                                 // 24
};

ASSERT_SIZE(EERasterizerChoice, 0x28);

extern std::vector<EERasterizerChoice> DAT_00919880;

#endif
