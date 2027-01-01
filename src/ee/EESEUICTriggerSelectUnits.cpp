#include "EEUICSelectUnits.h"

#include "../lle/GERasterizer.h"
#include "../lle/GEWindow.h"
#include "EEMouse.h"
#include "EERenderObject.h"
#include "EESEALasso.h"
#include "EESEAMouseClick.h"
#include "EEUnit.h"
#include "EEUnitPicker.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

EESEUICTriggerSelectUnits::EESEUICTriggerSelectUnits(UIForm *form, U32 id, U32 index, EEAMouseClick *click, EEALasso *lasso)
    : EEUICSelectUnits(form, id, index, click, lasso)
{
    mIsRightButton = false;
}

EESEUICTriggerSelectUnits::~EESEUICTriggerSelectUnits()
{
}

S32 EESEUICTriggerSelectUnits::MouseLButtonDoublePressed()
{
    EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->mPosition, false);

    if (unit != NULL) {
        if (unit->GetComplexUnit() != NULL)
            mLasso->FUN_0040337d(DAT_008d2768.GetViewRectangle(), EEAMouseClick::kAdds, unit->mClass->mIndex,
                                 unit->mUnitID);
        unit->FUN_004fcad3();
    }
    gMouse->FUN_0053a0ce(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight()));
    SetDisplayMode(kDisplayHidden);
    ReleaseCapturedMouse();
    mIsRectangle = false;
    return 0;
}

S32 EESEUICTriggerSelectUnits::MouseLButtonUp()
{
    GE3DPoint place;
    GERectangle rectangle;
    RTSTile *tile;

    FUN_0066326e(GetMouseLocation(), tile, place, false);
    if (mIsRectangle) {
        mIsRectangleDrawn = false;
        const GE2DPoint *corner = &mStart;
        rectangle.SetTop(corner->GetY());
        rectangle.SetLeft(corner->GetX());
        corner = &mEnd;
        rectangle.SetBottom(corner->GetY());
        rectangle.SetRight(corner->GetX());
        if (rectangle.GetLeft() > rectangle.GetRight()) {
            KEPT left = rectangle.GetLeft();
            rectangle.SetLeft(rectangle.GetRight());
            rectangle.SetRight(left);
        }
        if (rectangle.GetTop() > rectangle.GetBottom()) {
            KEPT top = rectangle.GetTop();
            rectangle.SetTop(rectangle.GetBottom());
            rectangle.SetBottom(top);
        }
        if (mIsRightButton)
            ((EESEALasso *)mLasso)->FUN_005972b9(rectangle, 2);
        else
            mLasso->FUN_0040337d(rectangle, EEAMouseClick::kAdds, kUnitClassCount - 1, 0);
    } else if (DAT_00919470.GetViewRectangle().Contains(GetMouseLocation())) {
        if (mIsRightButton)
            mClick->FUN_00403cf1(place.GetX(), place.GetY(), true, EEAMouseClick::kIsQueued, false, 0.0f, false);
        else
            mClick->FUN_00403c1e(EEAMouseClick::kAdds);
    }
    gMouse->FUN_0053a0ce(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight()));
    SetDisplayMode(kDisplayHidden);
    ReleaseCapturedMouse();
    mIsRectangle = false;
    mIsRightButton = false;
    return 0;
}

S32 EESEUICTriggerSelectUnits::MouseRButtonDown()
{
    mIsRightButton = true;
    return MouseLButtonDown();
}

S32 EESEUICTriggerSelectUnits::MouseRButtonUp()
{
    S32 error = 0;

    if (mIsRightButton) {
        error = MouseLButtonUp();
        mIsRightButton = false;
    }
    return error;
}
