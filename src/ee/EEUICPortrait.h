// EEUICPortrait: the picture of the selected unit (from RTTI). A building's also shows how far what it makes is, and what
// it improves; a click ends that.
#ifndef EE_EEUICPORTRAIT_H
#define EE_EEUICPORTRAIT_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

class EEButtonObject;
class EEUnit;
class GEBitmap;
class GEText;

class EEUICPortrait : public UIControl {
public:
    EEUICPortrait(UIForm *form, const GERectangle &rectangle, U32 id, U32 index, bool isEditor);
    virtual ~EEUICPortrait();

    virtual S32 DrawPolygons();
    virtual S32 DrawText();
#ifdef PORT
    virtual void StretchPictures(float x, float y);
#endif
    virtual bool GetHelpString(UWideString &text) const;

protected:
    virtual S32 MouseLButtonDown();                 // takes back what is under the mouse
    virtual S32 MouseLButtonUp() { return 0; }
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown();                 // as the left one
    virtual S32 MouseRButtonUp() { return 0; }
    virtual void TabbedTo() {}
    virtual void TabbedFrom() {}

public:
    virtual S32 UpdateKeyboard() { return 0; }

    void FUN_006422bb(GERectangle &improvement, GERectangle &product) const;     // where each is, one over the other
    void FUN_006428d7(EEUnit *unit);                // shows it, or NULL
    void FUN_0064297d();                            // as it is now

private:
    // the names are ours
    GEText *mText;                                  // a0 how often it was improved
    GEBitmap *mPicture;                             // a4
    GERhombus *mProductBar;                         // a8 how far that is
    GERhombus *mRemainder;                          // ac the rest of a bar
    GERhombus *mImprovementBar;                     // b0
    EEUnit *mUnit;                                  // b4 with a reference
    EEButtonObject *mButton;                        // b8 of its picture, with a reference
    U32 mImprovementCount;                          // bc
    bool mHasProduct;                               // c0 it makes a unit or researches
    bool mHasImprovement;                           // c1
    bool mIsEditor;                                 // c2 nothing asks
};

ASSERT_SIZE(EEUICPortrait, 0xc4);

#endif
