// EEUIFMGStatusBar: a bar with a picture, for the hit points or the power of the selected unit: a click improves how
// many it can have (from RTTI).
#ifndef EE_EEUIFMGSTATUSBAR_H
#define EE_EEUIFMGSTATUSBAR_H

#include "../common/StaticAssert.h"
#include "EEUIBUpgrade.h"

class GEBitmap;
class GEText;
class UIBitmap;
class UILayoutUtility;
class UIStatusBar;

class EEUIFMGStatusBar : public EEUIBUpgrade {
public:
    EEUIFMGStatusBar(U32 id, U32 index, const UILayoutUtility &layout, U32 width, U32 height, const GERectangle &rectangle, UIForm *form, bool isEditor,
        bool canImprove);
    virtual ~EEUIFMGStatusBar();

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();

public:
    void FUN_00653151(const GE2DPoint &distance);       // moves the picture, if it can be improved
    const UWideString &FUN_00656f95() const;            // the first line of mValue
    const UWideString &FUN_00656fa4() const;            // and of mUnknown138
    void FUN_00656fb3(GEBitmap *picture, const GERectangle &rectangle);  // the picture that it has

    void SetCanImprove(bool canImprove) { mCanImprove = canImprove; }   // (our name)
    UIStatusBar *GetBar() const { return mBar; }                        // (our name)
    UITextLabel *GetValue() const { return mValue; }                    // (our name)
    UITextLabel *GetUnknown138() const { return mUnknown138; }          // (our name)

private:
    UIBitmap *mPicture;                         // 130
    UITextLabel *mValue;                        // 134 below the bar; the original's name, from an assertion
    UITextLabel *mUnknown138;                   // 138 above it: what it gains
    UIStatusBar *mBar;                          // 13c the original's name, too
    GEBitmap *mUnknown140;                      // 140
    GEBitmap *mUnknown144;                      // 144
    GEText *mCountText;                         // 148 how many improvements are queued
    bool mIsPressed;                            // 14c the picture is a pixel further
    bool mHasCount;                             // 14d
    bool mCopiedCanImprove;                     // 14e
    bool mCanImprove;                           // 14f without, clicks do nothing, and it has no border
};

ASSERT_SIZE(EEUIFMGStatusBar, 0x150);

#endif
