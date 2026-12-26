// UIListBox: a control with lines of which one can be selected, with a scroll
// bar if there are more than fit (lle's exports, ee's constructors). ee has it
// for lines of its own, too. It isn't decompiled yet: this has only what's
// inline; EEAWonNet.cpp has three of the others for its games.
#ifndef LLE_UILISTBOX_H
#define LLE_UILISTBOX_H

#include "UIControl.h"
#include "UIScrollBar.h"
#include "UWideString.h"

#include <vector>

class TMPoll;

template <class T> class UIListBox : public UIControl {
public:
    virtual ~UIListBox();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseLButtonDoublePressed();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();

public:
    virtual S32 MouseWheelTurned(S32 delta);
    virtual void SetLocation(const GE2DPoint &location);

protected:
    virtual void TabbedTo();
    virtual void TabbedFrom();

public:
    virtual S32 UpdateKeyboard();
    virtual void AppendLine(const T &line);
    virtual void AppendStringArray(std::vector<T> &lines);
    virtual void ChangeSelectionIndex(U32 index, bool shouldTrigger, bool shouldScroll);
    virtual void ClearSelection();
    virtual void DeleteAllEntries();
    virtual void DeleteLine(U32 index);

protected:
    virtual void ButtonDown();
    virtual void ButtonUp();
    virtual U32 GetNumLines() const;
    virtual void ProcessDown();
    virtual void ProcessEnd();
    virtual void ProcessHome();
    virtual void ProcessUp();

public:
    S32 GetCurrentSelection(U32 &index) const;      // 0, or an error if nothing is selected
    U32 GetDisplayLine() const;                     // the first that is shown
    U32 GetLineCount() const;
    const std::vector<T> &GetDataArray() const { return mLines; }
    const T &GetData(U32 index) const { return mLines[index]; }
    T &GetLine(U32 index) { return mLines[index]; }        // to change it (our name)
    const UIScrollBar *GetScrollBar() const { return mScrollBar; }
    void SetStartingDisplayLine(U32 line)
    {
        if (mScrollBar != 0)
            mScrollBar->SetCurrentRangeValue(line);
    }

protected:
    // the fields' names are ours
    std::vector<T> mLines;
    std::vector<T> mCopiedLines;
    GERectangle mTextRectangle;
    GERectangle mCopiedTextRectangle;
    GEColor mUnknowne0;
    GEColor mUnknownec;
    GEColor mUnknownf8;
    GERhombus *mSelectedBackground;                 // 104
    GERhombus *mUnknown108;
    UIScrollBar *mScrollBar;                        // 10c  or 0
    TMPoll *mUnknown110;
    TMPoll *mUnknown114;
    float mScrollBarBgOpacity;                      // 118
    U32 mNumberLinesDisplayed;                      // 11c
    U32 mSelectedIndex;                             // 120
    U32 mListDrawCount;                             // 124
    U32 mLineHeight;                                // 128
    bool mAutoSelect;                               // 12c
    bool mUnknown12d;
    bool mScrollBarCaptured;                        // 12e
    unsigned char mUnknown12f[4];
    bool mHasSelection;                             // 133
};

#ifndef PORT
template class LLE_API UIListBox<UWideString>;
#endif

typedef UIListBox<UWideString> UIListBoxUWideString;
ASSERT_SIZE(UIListBoxUWideString, 0x134);

#endif
