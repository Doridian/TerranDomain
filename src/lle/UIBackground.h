// UIBackground: what a form shows behind its controls, one of several, drawn in
// the order of their priority (lle's exports).
#ifndef LLE_UIBACKGROUND_H
#define LLE_UIBACKGROUND_H

#include "GERectangle.h"
#include "UILayoutUtility.h"

class UIForm;

class LLE_API UIBackground {
public:
    UIBackground(U32 id, const UILayoutUtility &layout, UIForm *form, U32 drawPriority, bool isVisible);
    virtual ~UIBackground();

    virtual void Close();
    virtual void Open();
    virtual void RelayoutBackground();
    virtual S32 LoadBackground() = 0;
    virtual S32 DrawBackground(const GERectangle &rectangle) = 0;   // the part of it in the rectangle
    virtual S32 UnloadBackground() = 0;

    U32 GetBackgroundID() const { return mID; }
    U32 GetDrawPriority() const { return mDrawPriority; }
    UIForm *GetForm() { return mForm; }
    bool GetIsVisible() const { return mIsVisible; }
    const GERectangle &GetRectangle() const { return mRectangle; }
    void SetRectangle(const GERectangle &rectangle);    // and draws what it uncovers, if its form is the current one
    void SetVisibility(bool isVisible);

protected:
    UILayoutUtility mLayout;
    GERectangle mRectangle;
    U32 mID;
    U32 mDrawPriority;
    UIForm *mForm;
    bool mIsVisible;
};

ASSERT_SIZE(UIBackground, 0x44);

#endif
