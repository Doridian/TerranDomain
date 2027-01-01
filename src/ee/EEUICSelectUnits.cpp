#define GE2DPOINT_COPY_IMPORTED      // the inline copy constructor of GE2DPoint isn't used here
#include "EEUICSelectUnits.h"

#include "../lle/GELine.h"
#include "../lle/GERasterizer.h"
#include "../lle/GEViewport.h"
#include "../lle/GEWindow.h"
#include "../lle/InputSystem.h"
#include "../lle/ISKeyboard.h"
#include "../lle/UIForm.h"
#include "../lle/UMath.h"
#include "EEALasso.h"
#include "EEAMouseClick.h"
#include "EEMouse.h"
#include "EEPlayer.h"
#include "EERenderObject.h"
#include "EEUnit.h"
#include "EEUnitPicker.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#ifdef PORT
#include "../../port/Comforts.h"
#include "../common/Look.h"
#endif

const U32 kLineCount = 8;                       // (our name)

static GEColor DAT_00942590(0.0f, 0.0f, 0.0f);
static GEColor DAT_009425a0(1.0f, 1.0f, 1.0f);

EEUICSelectUnits::EEUICSelectUnits(UIForm *form, U32 id, U32 index, EEAMouseClick *click, EEALasso *lasso)
    : UIControl(0, id, GERectangle(DAT_00919470.GetViewRectangle().GetTopLeft(), 2.0f, 2.0f), form, index, 0)
    , mClick(click)
{
    mDisplayMode = kDisplayHidden;
    mIsRectangle = false;
    mIsRectangleDrawn = false;
    mClick->Reference();
    mLasso = lasso;
    mLasso->Reference();
    SetAlwaysDirty(true);
    mLines = new GELine[kLineCount];
    mLines[0].SetColor(DAT_00942590);
    mLines[1].SetColor(DAT_00942590);
    mLines[2].SetColor(DAT_00942590);
    mLines[3].SetColor(DAT_00942590);
    mLines[4].SetColor(DAT_009425a0);
    mLines[5].SetColor(DAT_009425a0);
    mLines[6].SetColor(DAT_009425a0);
    mLines[7].SetColor(DAT_009425a0);
}

EEUICSelectUnits::~EEUICSelectUnits()
{
    mClick->Dereference();
    mLasso->Dereference();
    delete[] mLines;
}

S32 EEUICSelectUnits::CopyData()
{
    GERectangle seen;

    if (mIsRectangle) {
        mDrawnRectangle.SetTop(UMFloor(mStart.GetY()));
        mDrawnRectangle.SetLeft(UMFloor(mStart.GetX()));
        mDrawnRectangle.SetBottom(UMFloor(mEnd.GetY()));
        mDrawnRectangle.SetRight(UMFloor(mEnd.GetX()));
        mDrawnRectangle.And(DAT_00919470.GetViewRectangle());
        if (mDrawnRectangle.GetLeft() > mDrawnRectangle.GetRight()) {
            KEPT left = mDrawnRectangle.GetLeft();
            mDrawnRectangle.SetLeft(mDrawnRectangle.GetRight());
            mDrawnRectangle.SetRight(left);
        }
        if (mDrawnRectangle.GetTop() > mDrawnRectangle.GetBottom()) {
            KEPT top = mDrawnRectangle.GetTop();
            mDrawnRectangle.SetTop(mDrawnRectangle.GetBottom());
            mDrawnRectangle.SetBottom(top);
        }
        DAT_00919470.GetViewRectangle().And(mDrawnRectangle, seen);
        SetRectangle(seen);
        mForm->RedrawIntersectControls(mRectangle);
        mIsRectangleDrawn = true;
    } else
        mIsRectangleDrawn = false;
    return UIControl::CopyData();
}

S32 EEUICSelectUnits::DrawPolygons()
{
    if (mIsRectangleDrawn) {
        mLines[0].SetStartPoint(GE2DPoint(mDrawnRectangle.GetLeft() + 1.0f, mDrawnRectangle.GetTop() + 1.0f));
        mLines[0].SetEndPoint(GE2DPoint(mDrawnRectangle.GetRight() + 1.0f, mDrawnRectangle.GetTop() + 1.0f));
        mLines[1].SetStartPoint(GE2DPoint(mDrawnRectangle.GetLeft() + 1.0f, mDrawnRectangle.GetTop() + 1.0f));
        mLines[1].SetEndPoint(GE2DPoint(mDrawnRectangle.GetLeft() + 1.0f, mDrawnRectangle.GetBottom() + 1.0f));
        mLines[2].SetStartPoint(GE2DPoint(mDrawnRectangle.GetLeft() + 1.0f, mDrawnRectangle.GetBottom()));
        mLines[2].SetEndPoint(GE2DPoint(mDrawnRectangle.GetRight() + 1.0f, mDrawnRectangle.GetBottom()));
        mLines[3].SetStartPoint(GE2DPoint(mDrawnRectangle.GetRight() + 1.0f, mDrawnRectangle.GetTop() + 1.0f));
        mLines[3].SetEndPoint(GE2DPoint(mDrawnRectangle.GetRight() + 1.0f, mDrawnRectangle.GetBottom() + 1.0f));
        mLines[4].SetStartPoint(GE2DPoint(mDrawnRectangle.GetLeft(), mDrawnRectangle.GetTop()));
        mLines[4].SetEndPoint(GE2DPoint(mDrawnRectangle.GetRight() + 1.0f, mDrawnRectangle.GetTop()));
        mLines[5].SetStartPoint(GE2DPoint(mDrawnRectangle.GetLeft(), mDrawnRectangle.GetTop()));
        mLines[5].SetEndPoint(GE2DPoint(mDrawnRectangle.GetLeft(), mDrawnRectangle.GetBottom()));
        mLines[6].SetStartPoint(GE2DPoint(mDrawnRectangle.GetLeft(), mDrawnRectangle.GetBottom() - 1.0f));
        mLines[6].SetEndPoint(GE2DPoint(mDrawnRectangle.GetRight(), mDrawnRectangle.GetBottom() - 1.0f));
        mLines[7].SetStartPoint(GE2DPoint(mDrawnRectangle.GetRight(), mDrawnRectangle.GetTop()));
        mLines[7].SetEndPoint(GE2DPoint(mDrawnRectangle.GetRight(), mDrawnRectangle.GetBottom()));
        DAT_00919794->Draw(mLines, kLineCount, GetScreenIndex());
    }
    return UIControl::DrawPolygons();
}

S32 EEUICSelectUnits::MouseLButtonDoublePressed()
{
    U32 flags = gISKeyboard->GetModifierState();
    EEUnit *unit = EEUnitPicker::DAT_009125d8.FUN_0050ec37(gMouse->mPosition, false);
    S32 error;

    if (unit != NULL && unit->mHitPoints > 0 && unit->GetPlayer() == EEWorld::DAT_00918300.GetOwnPlayer()) {
#ifdef PORT
        if (gLook.mHasComforts && flags == EEAMouseClick::kAddsOrRemoves)
            ComfortsSelectClass(unit->mClass->mIndex);
        else
#endif
        mLasso->FUN_0040337d(DAT_008d2768.GetViewRectangle(), flags, unit->mClass->mIndex, unit->mUnitID);
        gMouse->FUN_0053a0ce(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight()));
        SetDisplayMode(kDisplayHidden);
        ReleaseCapturedMouse();
        mIsRectangle = false;
        error = 0;
    } else {
        mIsLeftMouseButtonDown = true;
        error = MouseLButtonDown();
    }
    if (unit != NULL)
        unit->FUN_004fcad3();
    return error;
}

S32 EEUICSelectUnits::MouseLButtonUp()
{
    GERectangle rectangle;
    U32 flags = gISKeyboard->GetModifierState();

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
        mLasso->FUN_0040337d(rectangle, flags, kUnitClassCount - 1, 0);
    } else if (DAT_00919470.GetViewRectangle().Contains(GetMouseLocation()))
        mClick->FUN_00403c1e(flags);
    gMouse->FUN_0053a0ce(GERectangle(0.0f, 0.0f, (KEPT)DAT_009197a4->GetWidth(), (KEPT)DAT_009197a4->GetHeight()));
    SetDisplayMode(kDisplayHidden);
    ReleaseCapturedMouse();
    mIsRectangle = false;
    return 0;
}

S32 EEUICSelectUnits::MouseMove(const GE2DPoint &location)
{
    const GERectangle &view = DAT_00919470.GetViewRectangle();

    if (view.Contains(location))
        mEnd = location;
    else {
        // one pixel less at the bottom, but not at the right
        KEPT y = location.GetY() < view.GetTop() ? view.GetTop()
            : location.GetY() > view.GetBottom() - 1.0f ? view.GetBottom() - 1.0f : location.GetY();

        mEnd.SetX(location.GetX() < view.GetLeft() ? view.GetLeft()
                  : location.GetX() > view.GetRight() ? view.GetRight() : location.GetX());
        mEnd.SetY(y);
    }
    if (!mIsRectangle && mDisplayMode == kDisplayShown && mStart.DistanceTo(mEnd) >= 10.0f)
        mIsRectangle = true;
    return 0;
}

void EEUICSelectUnits::FUN_00643852(const GE2DPoint &mouse)
{
    mStart = mouse;
    gMouse->FUN_0053a0ce(DAT_00919470.GetViewRectangle());
    SetRectangle(GERectangle(mouse, mouse));
    CaptureKeyboard();
    CaptureMouse();
    ReleaseCapturedKeyboard();
    SetDisplayMode(kDisplayShown);
    UpdateMouse(mouse);
}

#ifdef PORT
// as small as the constructor makes it, and not the world's size: it's always dirty, and what is under it with it
void EEUICSelectUnits::StretchPictures(float, float)
{
    SetRectangle(GERectangle(DAT_00919470.GetViewRectangle().GetTopLeft(), 2.0f, 2.0f));
}
#endif
