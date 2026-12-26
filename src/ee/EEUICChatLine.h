// EEUICChatLine: a line of what players or the game say (from RTTI). It isn't decompiled yet: this is only
// what the main form needs of it.
#ifndef EE_EEUICCHATLINE_H
#define EE_EEUICCHATLINE_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

class GEText;
class TMPoll;
class UWideString;

class EEUICChatLine : public UIControl {
public:
    virtual ~EEUICChatLine();

    bool GetIsFree() const { return mDisplayMode == kDisplayHidden; }       // (our name)
    void FUN_00640eb8(EEUICChatLine *other);        // shows what the other does, for as long as that has left
    // shows a text for a time in milliseconds; how much of the text there was room for
    U32 FUN_006410d8(const GEColor &color, const UWideString &name, const UWideString &text, U32 time);

    unsigned char mUnknowna0[0x10];
    TMPoll *mPoll;                                  // b0 until it goes (these three: our names)
    GEText *mName;                                  // b4
    GEText *mText;                                  // b8
    unsigned char mUnknownbc[0xc];
    U32 mUnknownc8;                                 // c8 how far down it is moved, for the text of a scenario above it
    unsigned char mUnknowncc[4];
};

ASSERT_SIZE(EEUICChatLine, 0xd0);

#endif
