// EEUIBUpgrade: something of the selected unit that can be improved: a click improves it, one with the right button
// takes that back (from RTTI).
#ifndef EE_EEUIBUPGRADE_H
#define EE_EEUIBUPGRADE_H

#include "../common/StaticAssert.h"
#include "../lle/UIButton.h"
#include "../lle/UWideString.h"

class EEUnit;
class UITextLabel;

const S32 kUpgradeNone = 16;                    // in place of a kind: nothing to improve (our name)

class EEUIBUpgrade : public UIButton {
public:
    EEUIBUpgrade(U32 id, const GE2DPoint &location, U32 width, U32 height, UIForm *form, U32 index, bool isEditor,
        U32 borderThickness);
    virtual ~EEUIBUpgrade() {}

    virtual S32 CopyData();
    virtual S32 DrawText();
    virtual bool GetHelpString(UWideString &text) const;

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();

public:
    virtual void SetDirty(bool isDirty);

protected:
    virtual void ButtonDown();
    virtual void ButtonUp();
    virtual void MouseOver();

public:
    // whether it can be improved now, and whose; text says why not
    virtual bool FUN_00640476(EEUnit **unit, UWideString *text);
    virtual bool FUN_0064050d();                // whether it can never be

    void FUN_00640aa3(const UWideString &text); // the label's, and whether it has a border

    S32 GetImprovement() const { return mImprovement; }                         // (our name)
    void SetImprovement(S32 improvement) { mImprovement = improvement; }        // (our name)
    void SetLabel(UITextLabel *label) { mLabel = label; }                       // (our name)
    void SetCount(S32 count)                                                    // (our name)
    {
        if (mCount != count)
            SetDirty(true);
        mCount = count;
    }

protected:
    UWideString mUnknown104;                    // 104
    S32 mImprovement;                           // 118 its kind, a kUpgrade...
    UITextLabel *mLabel;                        // 11c or NULL
    U32 mWhenSaid;                              // 120 why it can't be improved
    S32 mHelpLevel;                             // 124 the level that the help string was made for
    S32 mCount;                                 // 128 how many improvements are queued
    bool mIsEditor;                             // 12c in the scenario editor
    bool mIsFinal;                              // 12d what FUN_0064050d last said
};

ASSERT_SIZE(EEUIBUpgrade, 0x130);

#endif
