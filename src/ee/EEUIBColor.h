// EEUIBColor: a button that shows a player's color, and goes to the next one (from RTTI)
#ifndef EE_EEUIBCOLOR_H
#define EE_EEUIBCOLOR_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UIButton.h"

class GE2DPoint;
class UIForm;

class EEUIBColor : public UIButton {
public:
    EEUIBColor(U32 color, U32 id, const GE2DPoint &location, UIForm *form, U32 index);
    virtual ~EEUIBColor() {}

    U32 GetColor() const { return mColor; }     // (our names)
    void FUN_0063e222(S32 color);      // after the last comes the first

protected:
    virtual S32 MouseLButtonUp();
    virtual S32 MouseRButtonDown() { return UIButton::MouseLButtonDown(); }
    virtual S32 MouseRButtonUp();

private:
    U32 mColor;                                 // 104 a row of FUN_00526b85's
};

ASSERT_SIZE(EEUIBColor, 0x108);

#endif
