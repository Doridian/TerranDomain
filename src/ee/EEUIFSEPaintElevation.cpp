#include "EEUIFSEPaintElevation.h"

#include "../lle/GE3DLine.h"
#include "../lle/GEWindow.h"
#include "../lle/InputSystem.h"
#include "../lle/ISEntity.h"
#include "../lle/ISKeyboard.h"
#include "../lle/UIForm.h"
#include "../lle/UIRadioButton.h"
#include "../lle/UISlider.h"
#include "../lle/UMath.h"
#include "Class_005900bb.h"
#include "EEAScroll.h"
#include "EEMap.h"
#include "EEMouse.h"
#include "EERenderObject.h"
#include "EESEAPaintElevation.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIFSEElevation.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "RTSTile.h"
#include "UnitFunctions.h"

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()
#define SPEND20(items) SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items), SPEND4(items)

const U32 kKeySpace = 0x39;                     // DirectInput's DIK_SPACE

// the ground's elevations, in steps (our names)
#define LEVEL_HEIGHT 0.20412413775920868f
#define LEVELS_PER_HEIGHT 4.898979663848877f
#define HALF_LEVELS_PER_HEIGHT 2.4494898319244385f
#define MOUNTAIN_LEVELS_PER_HEIGHT 1.2247449159622192f

// (our name)
static inline float GetHeightAt(U32 x, U32 y)
{
    return EEWorld::DAT_00918300.GetMap()->FUN_004039ac(x, y)->GetHeight();
}

EEUIFSEPaintElevation::EEUIFSEPaintElevation(EEAScroll *scroll, Class_005900bb *brush, U32 id,
                                             const GE2DPoint &location, U32 width, U32 height, UIForm *form,
                                             U32 index)
    : EEUIFSEPaint(scroll, brush, id, location, width, height, form, index)
{
    mDrawnTileX = 0;
    mDrawnTileY = 0;
    mDrawnLevel = 0;
}

EEUIFSEPaintElevation::~EEUIFSEPaintElevation()
{
}

EESEAPaint *EEUIFSEPaintElevation::FUN_0059428d()
{
    RTSTile *tile;
    ISEntity *spacebar;
    S32 x;
    S32 y;
    signed char level = 0;
    S32 error = gISKeyboard->GetEntity(kKeySpace, spacebar);

    if (GetRightMouseButtonDown() == true) {
        if (((UIRadioButton *)gUIManager->GetScenarioEditor()->GetControlById(kElevationLevels))->GetIsChecked() == true)
            level = UMFloor(GetHeightAt(mDrawnTileX, mDrawnTileY)
                * LEVELS_PER_HEIGHT + 0.00001f);
        else if (((UIRadioButton *)gUIManager->GetScenarioEditor()->GetControlById(kElevationMountains))->GetIsChecked()
            == true)
            level = UMFloor(GetHeightAt(mDrawnTileX, mDrawnTileY)
                * MOUNTAIN_LEVELS_PER_HEIGHT + 0.00001f);
    } else if (error == keseOK && spacebar->GetValue() > 0) {
        FUN_0066322b(GetMouseLocation(), tile, x, y, false);
        level = UMFloor(tile->GetHeight() / (EEWorld::DAT_00918300.GetMap()->mMaximumSlope * 0.5f) + 0.00001f);
    } else {
        bool isLevels = ((UIRadioButton *)mForm->GetControlById(kElevationLevels))->GetIsChecked();
        UIForm *form = mForm;
        if (isLevels == true) {
            UISlider *slider = (UISlider *)form->GetControlById(kElevationLevelSlider);
            level = slider->GetMaxRange() - slider->GetCurrentRangeValue() - kElevationLowest;
        } else {
            UISlider *slider = (UISlider *)form->GetControlById(kElevationMountainSlider);
            level = (S32)((float)(slider->GetMaxRange() - slider->GetCurrentRangeValue()) - 6.0f);
        }
    }
    EESEAPaint *action = new EESEAPaintElevation(level);
    mIsBetween = false;
    return action;
}

S32 EEUIFSEPaintElevation::MouseLButtonUp()
{
    S32 result = EEUIFSEPaint::MouseLButtonUp();
    if (GetRightMouseButtonDown())
        result = MouseRButtonDown();
    return result;
}

S32 EEUIFSEPaintElevation::MouseMove(const GE2DPoint &location)
{
    GE3DLine line;
    GE3DPoint point;
    float height;                               // first how far away the plane is
    S32 result = 0;

    if (GetHasMouseCapture() && GetRightMouseButtonDown() && !GetLeftMouseButtonDown()) {
        S32 level = 0;
        S32 old;
        S32 levels;
        EEWorld::DAT_00918300.GetMap()->FUN_00512075(location, line);
        line.Intersects(mPlane, height);
        line.GetPointAt(height, point);
        height = mDrawnLevel * LEVEL_HEIGHT + point.GetZ() - mPlane.GetPoint().GetZ();
        if (((UIRadioButton *)gUIManager->GetScenarioEditor()->GetControlById(kElevationLevels))->GetIsChecked() == true) {
            level = (S32)(float)UMFloor(height * LEVELS_PER_HEIGHT + 0.00001f);
            levels = level;
            old = (S32)(float)UMFloor(EEWorld::DAT_00918300.GetMap()->GetTile(mDrawnTileX, mDrawnTileY)->GetHeight()
                * HALF_LEVELS_PER_HEIGHT + 0.00001f);
        } else if (((UIRadioButton *)gUIManager->GetScenarioEditor()->GetControlById(kElevationMountains))->GetIsChecked()
            == true) {
            level = (S32)(float)UMFloor(height * MOUNTAIN_LEVELS_PER_HEIGHT + 0.00001f);
            levels = level * 4;
            old = (S32)(float)UMFloor(EEWorld::DAT_00918300.GetMap()->GetTile(mDrawnTileX, mDrawnTileY)->GetHeight()
                * HALF_LEVELS_PER_HEIGHT + 0.00001f);
        } else {
            old = 0;
            levels = 0;
        }
        if (level != old && levels >= -kElevationLowest && levels <= kElevationHighest) {
            EESEAPaintElevation *action = new EESEAPaintElevation(level);
            if (action->FUN_00598362(mDrawnTileX - mDrawnSize, mDrawnTileY + mDrawnSize, mDrawnTileX + mDrawnSize,
                                     mDrawnTileY - mDrawnSize))
                gUserInterfaceThread->FUN_0066192f(action);
            action->Dereference();
        }
    } else
        result = EEUIFSEPaint::MouseMove(location);
    return result;
}

S32 EEUIFSEPaintElevation::MouseRButtonDown()
{
    GEVector normal(1.0f, -1.0f, 0.0f);
    GE3DLine line;
    GE3DPoint point;
    GERectangle view(DAT_00919470.GetViewRectangle());
    RTSTile *tile = EEWorld::DAT_00918300.GetMap()->FUN_0051237d(GetMouseLocation(), point, false);

    if (tile != NULL) {
        SPEND20(EEWorld::DAT_00918300.mUnknown9c0), SPEND4(EEWorld::DAT_00918300.mUnknown9c0),
            SPEND4(EEWorld::DAT_00918300.mUnknown9c0), SPEND4(EEWorld::DAT_00918300.mUnknown9c0);
        CaptureMouse();
        gMouse->SetBounds(view);
        mScroll->mRectangle = GERectangle(view.GetLeft(), view.GetTop(), view.GetRight() - 1.0f,
                                          view.GetBottom() - 1.0f);
        mDrawnTileX = (S32)point.GetX();
        mDrawnTileY = (S32)point.GetY();
        mDrawnLevel = UMFloor(tile->GetHeight() * LEVELS_PER_HEIGHT + 0.00001f);
        point.SetZ(tile->GetHeight());
        mPlane.Define(point, normal);
        mDrawnSize = mBrush->mSize;
    }
    return 0;
}

S32 EEUIFSEPaintElevation::MouseRButtonUp()
{
    GERectangle screen(0.0f, 0.0f, (float)DAT_009197a4->GetWidth(), (float)DAT_009197a4->GetHeight());

    if (GetHasMouseCapture() && !GetLeftMouseButtonDown()) {
        ReleaseCapturedMouse();
        gMouse->FUN_0053a0ce(screen);
        mScroll->mRectangle = GERectangle(0.0f, 0.0f, screen.GetRight() - 1.0f, screen.GetBottom() - 1.0f);
    }
    return 0;
}
