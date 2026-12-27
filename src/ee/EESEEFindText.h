// EESEEFindText: the enter key in one of the scenario's texts (from RTTI). A text that is three
// strokes and numbers with commas between them becomes the game's texts with these numbers.
#ifndef EE_EESEEFINDTEXT_H
#define EE_EESEEFINDTEXT_H

#include "../common/StaticAssert.h"
#include "../lle/UIEvent.h"

class EESEEFindText : public UIEvent {
public:
    virtual ~EESEEFindText() {}

    virtual S32 ProcessEvent(UIForm *form, UIEntity *entity);
};

ASSERT_SIZE(EESEEFindText, 0xc);

#endif
