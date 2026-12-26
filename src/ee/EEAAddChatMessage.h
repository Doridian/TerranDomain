// EEAAddChatMessage: a line of the lobby's chat (from RTTI).
#ifndef EE_EEAADDCHATMESSAGE_H
#define EE_EEAADDCHATMESSAGE_H

#include "../common/StaticAssert.h"
#include "EEAction.h"
#include "../lle/UWideString.h"

class EEAAddChatMessage : public EEAction {
public:
    EEAAddChatMessage(const UWideString &text, bool isOwn)
    {
        mText = text;
        mIsOwn = isOwn;
    }
    virtual ~EEAAddChatMessage() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    UWideString mText;
    bool mIsOwn;
};

ASSERT_SIZE(EEAAddChatMessage, 0x24);

#endif
