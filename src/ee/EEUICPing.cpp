// EEUICPing: the bar beside a player's name.
#include "EEUICPing.h"

#include "../lle/GERasterizer.h"
#include "Class_0052aa81.h"
#include "EmpireEarth.h"

// (our names)
const float kPieceWidth = 10.0f;
const float kPieceHeight = 10.0f;
const U32 kPieceStep = 12;

EEUICPing::EEUICPing(U32 id, const GE2DPoint &location, UIForm *form, U32 index)
    : UIControl(0, id, GERectangle(location, 60.0f, 10.0f), form, index, 0)
{
    GERectangle rectangle;

    rectangle.SetTop(location.GetY());
    rectangle.SetBottom(location.GetY() + kPieceHeight);
    for (U32 i = 0; i < kPingPieces; i++) {
        rectangle.SetLeft(location.GetX() + i * kPieceStep);
        rectangle.SetRight(rectangle.GetLeft() + kPieceWidth);
        mPieces[i].SetRectangle(rectangle);
        // both are the same green (docs/BUGS.md)
        if (i * kPieceStep <= 2 * kPieceStep)
            mPieces[i].SetColor(GEColor(0.0f, 1.0f, 0.0f));
        else
            mPieces[i].SetColor(GEColor(0.0f, 1.0f, 0.0f));
    }
    mShown = 0;
}

S32 EEUICPing::DrawPolygons()
{
    S32 result = UIControl::DrawPolygons();

    for (U32 i = 0; i < kPingPieces; i++) {
        if (i > mShown)
            break;

        U32 screen = DAT_00918ea8.mValues.mScreenID;

        result = GetRasterizer()->Draw(&mPieces[i], screen);
    }
    return result;
}

void EEUICPing::FUN_00641f37(float ping)
{
    S32 shown = (S32)(ping * 5.0f);

    if (shown != mShown) {
        SetDirty(true);
        mShown = shown;
    }
}

S32 EEUICPing::MouseMove(const GE2DPoint &)
{
    return 0;
}
