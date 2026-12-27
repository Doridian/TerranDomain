// EEUICChatLine: a line of what players or the game say (from RTTI): a name in bold, and the text behind it.
#ifndef EE_EEUICCHATLINE_H
#define EE_EEUICCHATLINE_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

class GEText;
class TMPoll;
class UIControlsTable;
class UWideString;

class EEUICChatLine : public UIControl {
public:
    EEUICChatLine(const GERectangle &rectangle, const UIControlsTable &data, UIForm *form);
    virtual ~EEUICChatLine();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

protected:
    virtual S32 MouseLButtonDown() { return 0; }
    virtual S32 MouseLButtonUp() { return 0; }
    virtual S32 MouseMove(const GE2DPoint &) { return 0; }
    virtual S32 MouseRButtonDown() { return 0; }
    virtual S32 MouseRButtonUp() { return 0; }
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    bool GetIsFree() const { return mDisplayMode == kDisplayHidden; }       // (our name)
    void FUN_00640eb8(EEUICChatLine *other);        // shows what the other does, for as long as that has left
    // shows a text for a time in milliseconds; how much of the text there was room for
    U32 FUN_006410d8(const GEColor &color, const UWideString &name, const UWideString &text, U32 time);

    // the names are ours, but those with a number
    GERectangle mTextRectangle;                     // a0 as it is drawn: moved down by mUnknownc8
    TMPoll *mPoll;                                  // b0 until it goes
    GEText *mName;                                  // b4
    GEText *mText;                                  // b8
    GEText *mCopiedName;                            // bc
    GEText *mCopiedText;                            // c0
    float mBackgroundOpacity;                       // c4
    U32 mUnknownc8;                                 // c8 how far down it is moved, for the text of a scenario above it
    bool mIsShown;                                  // cc
};

ASSERT_SIZE(EEUICChatLine, 0xd0);

#endif
