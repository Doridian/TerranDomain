#include "EEUIFSEPaint.h"

#include "../lle/GE2DPoint.h"
#include "../lle/GE3DPoint.h"
#include "../lle/GEWindow.h"
#include "Class_005900bb.h"
#include "EEAScroll.h"
#include "EEMap.h"
#include "EEMouse.h"
#include "EERenderObject.h"
#include "EESEAPaint.h"
#include "EEUIFScenarioEditor.h"
#include "EEUIManager.h"
#include "EEUserInterface.h"
#include "EEWorld.h"
#include "EmpireEarth.h"
#include "UnitFunctions.h"

// The compiler inlines so much in a function, and no more: the original has something that is gone
// but counts (docs/GAMECODE.md)
#define SPEND4(items) (items).size(), (items).size(), (items).size(), (items).size()

EEUIFSEPaint::EEUIFSEPaint(EEAScroll *scroll, Class_005900bb *brush, U32 id, const GE2DPoint &location, U32 width,
                           U32 height, UIForm *form, U32 index)
    : UIControl(0, id, GERectangle(location, width, height), form, index, 0)
{
    mBrush = brush;
    mScroll = scroll;
    mAction = NULL;
    mTileX = 0;
    mTileY = 0;
    mSize = 0;
    mIsBetween = false;
    SetAlwaysDirty(true);
}

EEUIFSEPaint::~EEUIFSEPaint()
{
    if (mAction != NULL)
        mAction->Dereference();
}

void EEUIFSEPaint::FUN_00593d9d()
{
    RTSTile *tile;
    S32 x;
    S32 y;

    if (FUN_0066322b(GetMouseLocation(), tile, x, y, false)) {
        mTileX = x;
        mTileY = y;
    }
}

S32 EEUIFSEPaint::CopyData()
{
    MouseMove(gMouse->mPosition);
    return UIControl::CopyData();
}

S32 EEUIFSEPaint::MouseLButtonDown()
{
    GE3DPoint point;
    GERectangle view(DAT_00919470.GetViewRectangle());
    RTSTile *tile;
    S32 x;
    S32 y;

    SPEND4(EEWorld::DAT_00918300.mUnknown9c0), SPEND4(EEWorld::DAT_00918300.mUnknown9c0);
    CaptureMouse();
    FUN_0066326e(GetMouseLocation(), tile, point, false);
    float placeX = point.GetX();
    float placeY = point.GetY();
    gMouse->SetBounds(view);
    mScroll->mRectangle = GERectangle(view.GetLeft(), view.GetTop(), view.GetRight() - 1.0f, view.GetBottom() - 1.0f);
    EESEAPaint *action = FUN_0059428d();
    mAction = action;
    if (mIsBetween) {
        x = (S32)(placeX - 0.5f);
        y = (S32)(placeY - 0.5f);
        tile = EEWorld::DAT_00918300.GetMap()->GetTile(x, y);
    } else {
        x = (S32)placeX;
        y = (S32)placeY;
    }
    if (tile != NULL) {
        mSize = mBrush->mSize;
        if (action->FUN_00598362(x - mSize, y + mSize, x + mSize, y - mSize))
            gUserInterfaceThread->FUN_0066192f(mAction);
    }
    mTileY = y;
    mTileX = x;
    return 0;
}

S32 EEUIFSEPaint::MouseLButtonUp()
{
    GERectangle screen(0.0f, 0.0f, (float)DAT_009197a4->GetWidth(), (float)DAT_009197a4->GetHeight());

    ReleaseCapturedMouse();
    if (mAction != NULL) {
        mAction->Dereference();
        mAction = NULL;
    }
    gMouse->FUN_0053a0ce(screen);
    mScroll->mRectangle = GERectangle(0.0f, 0.0f, screen.GetRight() - 1.0f, screen.GetBottom() - 1.0f);
    return 0;
}

S32 EEUIFSEPaint::MouseMove(const GE2DPoint &location)
{
    GE2DPoint from;
    GE3DPoint point;
    std::vector<GE2DPoint> points;
    bool isAny = false;
    EEMap *map = EEWorld::DAT_00918300.GetMap();
    RTSTile *tile;
    S32 x;
    S32 y;

    if (mAction != NULL) {
        FUN_0066326e(location, tile, point, false);
        float placeX = point.GetX();
        float placeY = point.GetY();
        if (mIsBetween) {
            x = (S32)(placeX - 0.5f);
            y = (S32)(placeY - 0.5f);
            tile = map->GetTile(x, y);
        } else {
            x = (S32)placeX;
            y = (S32)placeY;
        }
        if (tile != NULL && (x != mTileX || y != mTileY)) {
            from.SetX((S32)mTileX);
            from.SetY((S32)mTileY);
            GE2DPoint to((float)x, (float)y);
            from.InterpolateTo(to, 1.0f, points);
            for (U32 i = 1; i < points.size(); i++) {
                x = (S32)points[i].GetX();
                y = (S32)points[i].GetY();
                if (mAction->FUN_00598362(x - mSize, y + mSize, x + mSize, y - mSize))
                    isAny = true;
            }
            if (isAny)
                gUserInterfaceThread->FUN_0066192f(mAction);
        }
        mTileX = x;
        mTileY = y;
        gUIManager->GetScenarioEditor()->mBrush->FUN_0059051e(placeX, placeY, mIsBetween);
    }
    return 0;
}
