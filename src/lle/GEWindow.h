// GEWindow: a window of the system's (lle's exports).
#ifndef LLE_GEWINDOW_H
#define LLE_GEWINDOW_H

#include "GE2DPoint.h"

struct HWND__;

// the names are ours
enum {
    kWindowPlain = 0,               // nothing around it
    kWindowFramed = 1               // a title and borders: the sizes are without them
};

class LLE_API GEWindow {
public:
    GEWindow(HWND__ *window, U32 width, U32 height, U32 type, bool isOwned)
    {
        mWindow = window;
        mIsOwned = isOwned;
        mType = type;
        mWidth = width;
        mHeight = height;
    }
    ~GEWindow();

    const GE2DPoint &GetClientOrigin();             // asks the system
    U32 GetHeight() const { return mHeight; }
    HWND__ *GetOSRepresentation() const { return mWindow; }
    U32 GetWidth() const { return mWidth; }
    void Resize(U32 width, U32 height);

private:
    HWND__ *mWindow;
    GE2DPoint mClientOrigin;        // on the screen
    U32 mWidth;
    U32 mHeight;
    U32 mType;
    bool mIsOwned;                  // the destructor destroys it
};

ASSERT_SIZE(GEWindow, 0x1c);

#endif
