// EEAction: something for the user interface to do, posted to it by other
// parts. It isn't decompiled yet: this is only what others need of it.
#ifndef EE_EEACTION_H
#define EE_EEACTION_H

#include "../common/StaticAssert.h"
#include "../lle/UReferenceCounter.h"
#include "../lle/UWideString.h"

class EEAction : public UReferenceCounter {
public:
    EEAction() : mField_8(false) {}
    virtual ~EEAction() {}

    virtual void FUN_0040164c() = 0;
    virtual void FUN_0056278e() = 0;

    bool mField_8;
};

ASSERT_SIZE(EEAction, 0xc);

// A line of the lobby's chat
class EEAAddChatMessage : public EEAction {
public:
    EEAAddChatMessage(const UWideString &text, bool isOwn)
    {
        mText = text;
        mIsOwn = isOwn;
    }
    virtual ~EEAAddChatMessage() {}

    virtual void FUN_0040164c();
    virtual void FUN_0056278e();

    UWideString mText;
    bool mIsOwn;
};

ASSERT_SIZE(EEAAddChatMessage, 0x24);

#endif
