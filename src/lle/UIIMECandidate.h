// UIIMECandidate: the window with what the input method offers for what's
// typed, drawn by the game (lle's exports).
#ifndef LLE_UIIMECANDIDATE_H
#define LLE_UIIMECANDIDATE_H

#include "GERectangle.h"
#include "GERhombus.h"
#include "UWideString.h"

#include <vector>

class GEFont;
class GEText;
class UIManager;
// what the input method gives: Windows' CANDIDATELIST under the original's
// name; its fields' names are ours
enum { kIMECandidateCode = 2 };         // the style's: a code, not a reading
struct UIIMECandidateList {
    U32 mSize;                          // in bytes, with the strings after it
    U32 mStyle;
    U32 mCount;
    U32 mSelection;
    U32 mPageStart;
    U32 mPageSize;
    U32 mOffset[1];                     // of the strings, from the list's start
};

class LLE_API UIIMECandidate {
public:
    UIIMECandidate(UIManager *manager, float heightFactor, float widthFactor, GEFont *font);
    virtual ~UIIMECandidate();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual S32 MouseLButtonDown(const GE2DPoint &location);
    virtual S32 MouseLButtonUp(const GE2DPoint &location);

    void CloseCandidateWindow();
    const GERectangle &GetIMECandidateRectangle() const { return mRectangle; }
    const std::vector<UWideString> &GetIMECandidateStrings() const { return mStrings; }
    GEText *GetIMECandidateTextObject() const { return mText; }
    const GERectangle &GetIMECopyCandidateRectangle() const { return mCopiedRectangle; }
    void OpenCandidateWindow(const GERectangle &screen, const GERectangle &control);
    void SetCandidateList(const UIIMECandidateList &candidates, float left);

private:
    std::vector<UWideString> mStrings;
    std::vector<UWideString> mCopiedStrings;
    GERectangle mRectangle;
    GERectangle mCopiedRectangle;
    GERhombus mBackground;
    GERhombus mSelection;
    UIManager *mManager;
    GEText *mText;
    GEText *mCopiedText;
    float mHeightFactor;            // of the screen
    float mWidthFactor;
    S32 mSelected;                  // of those that are shown
    S32 mCopiedSelected;
};

ASSERT_SIZE(UIIMECandidate, 0x90);

#endif
