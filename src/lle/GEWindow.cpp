#include "GEWindow.h"

#include "../common/Platform.h"

GEWindow::~GEWindow()
{
    if (mIsOwned)
        DestroyWindow(mWindow);
}

const GE2DPoint &GEWindow::GetClientOrigin()
{
    POINT origin = { 0, 0 };
    ClientToScreen(mWindow, &origin);
    mClientOrigin.SetX(origin.x);
    mClientOrigin.SetY(origin.y);
    return mClientOrigin;
}

void GEWindow::Resize(U32 width, U32 height)
{
    if (mType == kWindowFramed) {
        RECT rectangle;
        GetWindowRect(mWindow, &rectangle);
        rectangle.left = 0;
        rectangle.top = 0;
        rectangle.right = width;
        rectangle.bottom = height;
        AdjustWindowRect(&rectangle, WS_OVERLAPPEDWINDOW, FALSE);
        SetWindowPos(mWindow, 0, 0, 0, rectangle.right - rectangle.left, rectangle.bottom - rectangle.top, SWP_NOMOVE);
    } else
        SetWindowPos(mWindow, 0, 0, 0, width, height, SWP_NOMOVE);
    mWidth = width;
    mHeight = height;
}
