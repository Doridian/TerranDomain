// UIListBox: a control with lines of which one can be selected, with a scroll
// bar if there are more than fit (lle's exports, ee's constructors). ee has it
// for lines of its own, too. The bodies are in UIListBox.inl.
#ifndef LLE_UILISTBOX_H
#define LLE_UILISTBOX_H

#include "UIControl.h"
#include "UIScrollBar.h"
#include "UWideString.h"

#include <algorithm>
#include <vector>

class TMPoll;

// what fires a list's events, the database's numbers; the names are ours
enum {
    kTriggerSelectionChanged = 0x3eb,
    kTriggerDoublePressed = 0x3ec,
    kTriggerLineDown = 0x3ef,
    kTriggerLineUp = 0x3f0
};

// keeps a line where it's put
template <class T> class UILBNoSort {
public:
    bool operator()(const T &, const T &) const { return false; }
};

template <class T> class UIListBox : public UIControl {
public:
    virtual ~UIListBox();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();

protected:
    friend class UIComboBox;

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
#ifdef PORT
    void FollowSize(U32 lineHeight);                // the rectangle and the letters have changed
#endif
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
    typedef typename std::vector<T>::iterator Iterator;

    UIListBox(U32 id, UNCHANGED std::vector<T> &lines, U32 lineHeight, bool autoSelect, const GERectangle &rectangle,
              UIForm *form, U32 index, U32 borderThickness);

    Iterator Begin() { return mLines.begin(); }
    Iterator End() { return mLines.end(); }
    void ChangeWidth(U32 width);
    bool FindString(const T &line, U32 &index) const;
    S32 GetCurrentSelection(U32 &index) const;      // 0, or an error if nothing is selected
    const T &GetData(U32 index) const { return mLines[index]; }
    const std::vector<T> &GetDataArray() const { return mLines; }
    U32 GetDisplayLine() const;                     // the first that is shown
    bool GetHasSelection() const { return mHasSelection; }
#if defined(UILISTBOX_COUNT_IMPORTED) && !defined(PORT)
    // as GE3DPOINT_ASSIGN_IMPORTED (GE3DPoint.h)
    U32 GetLineCount() const;
#else
    U32 GetLineCount() const { return mLines.size(); }
#endif
    T &GetLine(U32 index) { return mLines[index]; }        // to change it (our name)
    U32 GetNumberLinesDisplayed() const { return mNumberLinesDisplayed; }
    const UIScrollBar *GetScrollBar() const { return mScrollBar; }
    bool GetScrollBarCaptured() const { return mScrollBarCaptured; }
    GERhombus *GetSelectedBackground() const { return mSelectedBackground; }
    // from this index on, where the sorter has it
    template <class Less> void InsertLine(const T &line, U32 index, UNCHANGED Less &less)
    {
        Iterator at = mLines.begin() + index;
        U32 inserted;
        at = std::lower_bound(at, mLines.end(), line, less);
#ifdef PORT
        inserted = at - mLines.begin();         // the original asks after the insertion, which may move them
#endif
        if (at != mLines.end())
            mLines.insert(at, line);
        else
            mLines.push_back(line);
#ifndef PORT
        inserted = at - mLines.begin();
#endif
        SetDirty(true);
        if (mSelectedIndex >= inserted && GetNumLines() > 1)
            mSelectedIndex++;
        CheckScrollBar();
    }
    void InsertLine(const T &line, U32 index) { InsertLine(line, index, UILBNoSort<T>()); }
    void ReplaceLine(const T &line, U32 index);
    bool ScrollBarExists() { return mScrollBar ? true : false; }
    void SetAutoSelect(bool autoSelect) { mAutoSelect = autoSelect; }
    void SetFocusedRectColor(const GEColor &color) { mFocusedRectColor = color; }
    void SetScrollBarBgColor(const GEColor &color);
    void SetScrollBarBgOpacity(float opacity);
    void SetScrollBarCurrentRange(U32 value)
    {
        if (mScrollBar != 0)
            mScrollBar->SetCurrentRangeValue(value);
    }
    void SetStartingDisplayLine(U32 line)
    {
        if (mScrollBar != 0)
            mScrollBar->SetCurrentRangeValue(line);
    }
    void Sort();

protected:
    void CheckScrollBar();                          // makes it, or has it deleted
    S32 DrawScrollBarText();
    const std::vector<T> &GetCopyLineArray() const { return mCopiedLines; }
    const GERectangle &GetCopyTextRectangle() const { return mCopiedTextRectangle; }
    U32 GetDrawCount() const { return mListDrawCount; }

    // the fields' names are ours
    std::vector<T> mLines;
    std::vector<T> mCopiedLines;                    // those that are shown
    GERectangle mTextRectangle;
    GERectangle mCopiedTextRectangle;
    GEColor mScrollBarBgColor;
    GEColor mFocusedRectColor;                      // around the selected line, with the tab stop
    GEColor mCopiedFocusedRectColor;
    GERhombus *mSelectedBackground;                 // 104
    GERhombus *mCopiedSelectedBackground;
    UIScrollBar *mScrollBar;                        // 10c  or 0
    TMPoll *mRepeatTimer;                           // of 0.1 s, for keys that are held
    TMPoll *mDelayTimer;                            // of 0.5 s, before it repeats
    float mScrollBarBgOpacity;                      // 118
    U32 mNumberLinesDisplayed;                      // 11c
    U32 mSelectedIndex;                             // 120
    U32 mListDrawCount;                             // 124
    U32 mLineHeight;                                // 128
    bool mAutoSelect;                               // 12c  the line under the mouse
    bool mIsLineHeld;                               // by the mouse
    bool mScrollBarCaptured;                        // 12e
    bool mCopiedHasFocus;
    bool mCopiedHasSelection;                       // and it's in view
    bool mDeletesScrollBar;                         // at the next CopyData
    bool mCopiedHasScrollBar;
    bool mHasSelection;                             // 133
};

// UIListBox.cpp and ee's lists: the bodies, before an instance is made
#ifdef UILISTBOX_BODIES
#include "UIListBox.inl"
#endif

#ifndef PORT                                    // the port's is made in UIListBox.cpp
#ifndef LLE_BUILD
extern                                          // it's lle's: no bodies of it in ee
#endif
template class LLE_API UIListBox<UWideString>;
#endif

typedef UIListBox<UWideString> UIListBoxUWideString;
ASSERT_SIZE(UIListBoxUWideString, 0x134);

#endif
