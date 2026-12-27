// EEUIBColor: a field with a player's colour in the set-up of a game. The left button goes to the next colour, the right
// one back.
#include "EEUIBColor.h"

#include "../lle/GERectangle.h"
#include "EEColorTable.h"

const U32 kColorCount = 16;                     // (our name)

EEUIBColor::EEUIBColor(U32 color, U32 id, const GE2DPoint &location, UIForm *form, U32 index)
    : UIButton(id, NULL, NULL, NULL, GERectangle(location, 25.0f, 25.0f), form, index, 3), mColor(color)
{
    UIControl::SetBgColor(EEColorTable::FUN_00526b85(color));
    SetBgOpacity(1.0f);
}

S32 EEUIBColor::MouseLButtonUp()
{
    FUN_0063e222(mColor + 1);
    return UIButton::MouseLButtonUp();
}

S32 EEUIBColor::MouseRButtonUp()
{
    FUN_0063e222(mColor - 1);
    UIButton::MouseLButtonUp();
    return 0;
}

void EEUIBColor::FUN_0063e222(S32 color)
{
    mColor = color;
    if (color >= (S32)kColorCount)
        mColor = 0;
    else if (color < 0)
        mColor = kColorCount - 1;
    SetBgColor(EEColorTable::FUN_00526b85(mColor));
}
