// UITriStateCheckBox: a box that's empty, checked or crossed (lle's exports).
#ifndef LLE_UITRISTATECHECKBOX_H
#define LLE_UITRISTATECHECKBOX_H

#include "UIButton.h"
#include "UITextLabel.h"

// the names are ours
enum {
    kCheckOff = 0,
    kCheckOn = 1,
    kCheckNot = 2,
    kCheckStateCount
};

class LLE_API UITriStateCheckBox : public UIButton {
public:
    UITriStateCheckBox(U32 id, const UWideString &text, GEFont *font, const GERectangle &rectangle, UIForm *form,
                       U32 index, U32 borderThickness);
    virtual ~UITriStateCheckBox() { delete mTextLabel; }

    virtual S32 CopyData();
    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual U32 GetType() const { return kControlTriStateCheckBox; }
    virtual void SetLocation(const GE2DPoint &location);
#ifdef PORT
    virtual void StretchPictures(float, float) {}       // they are everybody's
#endif

protected:
    virtual void TabbedTo() { UIButton::TabbedTo(); }
    virtual void TabbedFrom() { UIButton::TabbedFrom(); }
    virtual void ButtonUp()
    {
        CycleCheck();
        UIButton::ButtonUp();
    }

public:
    void ChangeWidth(U32 width);
    U32 GetCheckState() const { return mCheckState; }
    UITextLabel *GetTextLabel() const { return mTextLabel; }
    void SetCheckState(U32 state);
    void SetText(const UWideString &text, GEFont *font);

protected:
    void CycleCheck();

    UITextLabel *mTextLabel;                // or 0
    U32 mCheckState;
    bool mHasText;
};

ASSERT_SIZE(UITriStateCheckBox, 0x110);

#endif
