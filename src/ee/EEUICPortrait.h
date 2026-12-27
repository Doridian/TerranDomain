// EEUICPortrait: the picture of the selected unit (from RTTI). It isn't decompiled yet: this is only what the status
// box needs of it.
#ifndef EE_EEUICPORTRAIT_H
#define EE_EEUICPORTRAIT_H

#include "../common/StaticAssert.h"
#include "../lle/UIControl.h"

class EEUnit;

class EEUICPortrait : public UIControl {
public:
    EEUICPortrait(UIForm *form, const GERectangle &rectangle, U32 id, U32 index, bool isEditor);
    virtual ~EEUICPortrait();

    virtual S32 DrawPolygons();
    virtual S32 DrawText();
    virtual bool GetHelpString(UWideString &text) const;

protected:
    virtual S32 MouseLButtonDown();
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();
    virtual void TabbedTo();
    virtual void TabbedFrom();

public:
    virtual S32 UpdateKeyboard();

    void FUN_006428d7(EEUnit *unit);                // shows it, or NULL
    void FUN_0064297d();                            // as it is now

    unsigned char mUnknowna0[0x24];
};

ASSERT_SIZE(EEUICPortrait, 0xc4);

#endif
