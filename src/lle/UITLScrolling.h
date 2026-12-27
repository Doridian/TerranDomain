// UITLScrolling: a text that scrolls up by itself, over the whole control, a pixel at a time (lle's exports).
#ifndef LLE_UITLSCROLLING_H
#define LLE_UITLSCROLLING_H

#include "UITextLabel.h"

class TMPoll;

enum {
    kTriggerScrollingDone = 0x3f4       // the database's number, our name
};

class LLE_API UITLScrolling : public UITextLabel {
public:
    UITLScrolling(const UWideString &text, GEFont *font, U32 id, const GERectangle &rectangle, UIForm *form, U32 index,
                  U32 borderThickness);
    virtual ~UITLScrolling();

    virtual S32 CopyData();             // moves it, too
    virtual S32 DrawText();

protected:
    virtual void CheckScrollBar() {}

public:
    U32 GetPixelStartingOffset() const { return mPixelStartingOffset; }
    U32 GetStartingLine() const { return mStartingLine; }
    void PauseScrolling();
    void ResumeScrolling();
    // The delays are in milliseconds, before it begins and after it's done. The text's top begins startOffset
    // below the control's; it's done when its bottom is less than endOffset below that
    void ScrollText(float linesPerSecond, S32 startDelay, S32 endDelay, S32 startOffset, S32 endOffset);
    // all of it in about this time; a text that fits stays that long
    void ScrollText(U32 time, U32 endDelay);
    void SetPixelStartingOffset(U32 offset) { mPixelStartingOffset = offset; }
    void SetStartingLine(U32 line) { mStartingLine = line; }
    void StopScrolling();

private:
    // the fields' names are ours, but for the two that have functions
    std::vector<UWideString> mScrolledLines;    // 124 those that are shown
    GERectangle mScrolledRectangle;             // 134
    GEText *mScrolledText;                      // 144
    TMPoll *mStepTimer;                         // 148 for each pixel
    TMPoll *mStartTimer;                        // 14c
    TMPoll *mEndTimer;                          // 150
    U32 mStartingLine;                          // 154 the first that is shown
    U32 mCopiedStartingLine;                    // 158
    U32 mEndOffset;                             // 15c
    U32 mScrolledLineCount;                     // 160
    S32 mPixelStartingOffset;                   // 164 where on the screen it is
    S32 mCopiedPixelStartingOffset;             // 168
    bool mIsScrolling;                          // 16c
    bool mFieldAt16d;                           // nothing sets it
};

ASSERT_SIZE(UITLScrolling, 0x170);

#endif
