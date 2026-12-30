#include "RTSMouse.h"

#include "../lle/ErrorSystem.h"
#include "../lle/FSFileSpec.h"
#include "../lle/FSPath.h"
#include "../lle/GEColor.h"
#include "../lle/GEScreen.h"
#include "../lle/GETextureManager.h"
#include "../lle/InputSystem.h"
#include "../lle/ISMouse.h"
#include "../lle/TSScheduler.h"
#include "../lle/UMath.h"

#include <algorithm>

#ifdef PORT
#include "../../port/platform/Input.h"
#endif

#define RTS_FILE "C:\\sssi development\\RTS Engine\\Graphics\\RTSMouse.cpp"

static const char *DAT_008a8478[kMousePointerCount] = {
    "Textures\\Normal Pointer.tga",
    "Textures\\Attack Pointer.tga",
    "Textures\\Invalid Target Pointer.tga",
    "Textures\\Target Too Close Pointer.tga",
    "Textures\\Gather Pointer.tga",
    "Textures\\Build Pointer.tga",
    "Textures\\Blank Pointer.tga",
    "Textures\\No LOS.tga",
    "Textures\\Plus Pointer.tga",
    "Textures\\Blank Pointer.tga"                   // where the plus and the others are put together
};
static GEColor DAT_00912ff8(0.0f, 0.0f, 1.0f);      // where the pointers' pictures are see-through
static S32 DAT_008a84a0 = 100;                      // the least that the mouse moves at a time, but 0
static S32 DAT_008a84a4 = 100;

RTSMouse::RTSMouse()
{
    RECT desktop;

    ES_VERIFY_AT(RTS_FILE, 68, TSScheduler::CreateCriticalSection(this->mRenderLock) == keseOK);
    ES_VERIFY_AT(RTS_FILE, 69, TSScheduler::CreateCriticalSection(this->mInputLock) == keseOK);
    GetWindowRect(GetDesktopWindow(), &desktop);
    mUnknown88 = 1.0f;
    mBackground = &mBackground1;
    mUnknown8c = desktop.bottom - desktop.top;
    mLastBackground = &mBackground2;
    mUnknown90 = desktop.right - desktop.left;
    mWheel = 0;
    mPointer = 0;
    mUnknown9c = 8;
    mUnknowna4 = false;
    mIsDrawing = false;
    mUnknowna2 = false;
    mUnknowna3 = true;
    mIsInShiftMode = false;
    mSurface = NULL;
    mBackground1.mSurface = NULL;
    mBackground2.mSurface = NULL;
    for (U32 i = 0; i < kMousePointerCount; ++i)
        mPointers[i] = NULL;
}

RTSMouse::~RTSMouse()
{
    TSScheduler::DestroyCriticalSection(mInputLock);
    TSScheduler::DestroyCriticalSection(mRenderLock);
}

void RTSMouse::FUN_0051078a(GESurface *surface, const GE2DPoint &origin)
{
    GERectangle where;
    GERectangle to;
    S32 x = UMFloor(mDrawnPosition.GetX());
    S32 y = UMFloor(mDrawnPosition.GetY());
    S32 width = mSurface->GetWidth();
    S32 height = mSurface->GetHeight();

    if (x + width > (S32)surface->GetWidth())
        width = surface->GetWidth() - x;
    if (y + height > (S32)surface->GetHeight())
        height = surface->GetHeight() - y;
    to.SetTop(0.0f);
    to.SetLeft(0.0f);
    to.SetBottom(height);
    to.SetRight(width);
    where.SetTop(y + origin.GetY());
    where.SetLeft(x + origin.GetX());
    where.SetBottom(where.GetTop() + height);
    where.SetRight(where.GetLeft() + width);
    mBackground->mRectangle = GERectangle(x, y, x + width, y + height);
    surface->CopyTo(mBackground->mSurface, where, to, false);
}

S32 RTSMouse::FUN_005108ee(GESurface *surface, const GE2DPoint &origin, bool isWindowed)
{
    GERectangle from;
    GERectangle to;

    if (!mUnknowna3) {
        if (isWindowed) {
            mLastBackground = mBackground;
            to = mBackground->mRectangle;
        } else {
            to = mLastBackground->mRectangle;
            to.SetLeft(to.GetLeft() + origin.GetX());
            to.SetTop(to.GetTop() + origin.GetY());
            to.SetRight(to.GetRight() + origin.GetX());
            to.SetBottom(to.GetBottom() + origin.GetY());
        }
        from.SetTop(0.0f);
        from.SetLeft(0.0f);
        from.SetBottom(to.GetBottom() - to.GetTop());
        from.SetRight(to.GetRight() - to.GetLeft());
        return mLastBackground->mSurface->CopyTo(surface, from, to, false);
    }
    mUnknowna3 = false;
    return keseOK;
}

GESurface *RTSMouse::FUN_005109e3(U32 pointer) const
{
    if (pointer < kMousePointerCount)
        return mPointers[pointer];
    return NULL;
}

S32 RTSMouse::FUN_005109f7(const char *name, GEScreen *screen, GESurface *&surface)
{
    GEVideoMode mode = screen->GetCurrentMode();
    GESurfaceDescription description;
    FSFileSpec *file = NULL;
    S32 result;

    description.mIs3DRenderable = false;
    description.mWidth = 32;
    description.mHeight = 32;
    description.mType = kSurfaceOffscreen;
    description.mPixelFormat = mode.mPixelFormat;
    description.mPixelDepth = mode.mPixelDepth;
    description.mVolatility = 1;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIsTransparencyEnabled = true;
    if (surface == NULL)
        screen->CreateSurface(description, &surface);
    screen->GetTextureManager()->GetTexturePath()->FindFile(name, file);
    surface->Load(*file, kImageFileTGA);
    result = file->Close();
    delete file;
    surface->SetTransparencyColor(DAT_00912ff8);
    return result;
}

S32 RTSMouse::FUN_00510abc(GEScreen *screen)
{
    GEVideoMode mode = screen->GetCurrentMode();
    GESurfaceDescription description;
    S32 theResult = keseOK;

    for (U32 i = 0; i < kMousePointerCount && theResult == keseOK; ++i)
        theResult = FUN_005109f7(DAT_008a8478[i], screen, mPointers[i]);
    if (theResult == keseOK) {
        description.mIs3DRenderable = false;
        description.mIsTransparencyEnabled = false;
        description.mWidth = 32;
        description.mHeight = 32;
        description.mPixelFormat = mode.mPixelFormat;
        description.mPixelDepth = mode.mPixelDepth;
        description.mType = kSurfaceOffscreen;
        description.mVolatility = 0;
        description.mBackBufferCount = 0;
        description.mMipLevelCount = 0;
        if (mBackground1.mSurface == NULL) {
            theResult = screen->CreateSurface(description, &mBackground1.mSurface);
            ES_VERIFY_AT(RTS_FILE, 349, theResult == keseOK);
        }
        if (mBackground2.mSurface == NULL) {
            theResult = screen->CreateSurface(description, &mBackground2.mSurface);
            ES_VERIFY_AT(RTS_FILE, 356, theResult == keseOK);
        }
    }
    mUnknowna3 = true;
    return theResult;
}

void RTSMouse::FUN_00510bc2(GESurface *surface, const GE2DPoint &origin)
{
    GERectangle from;
    GERectangle where;

    where = mBackground->mRectangle;
    where.SetLeft(where.GetLeft() + origin.GetX());
    where.SetTop(where.GetTop() + origin.GetY());
    where.SetRight(where.GetRight() + origin.GetX());
    where.SetBottom(where.GetBottom() + origin.GetY());
    from.SetTop(0.0f);
    from.SetLeft(0.0f);
    from.SetBottom(where.GetBottom() - where.GetTop());
    from.SetRight(where.GetRight() - where.GetLeft());
    mSurface->CopyTo(surface, from, where, true);
}

void RTSMouse::FUN_00510c6e()
{
    mRenderLock->Enter();
    mIsDrawing = true;
    mDrawnPosition = mPosition;
    mSurface = FUN_005109e3(mPointer);
    mSurface->Reference();
    if (mIsInShiftMode) {
        GESurface *both = FUN_005109e3(9);
        GESurface *pointer = FUN_005109e3(mPointer);
        GESurface *plus = FUN_005109e3(mUnknown9c);
        float width = mSurface->GetWidth();
        float height = mSurface->GetHeight();

        if (pointer->CopyTo(both, GERectangle(0.0f, 0.0f, width, height), GERectangle(0.0f, 0.0f, width, height),
                            false) == keseOK) {
            if (plus->CopyTo(both, GERectangle(0.0f, 0.0f, width, height), GERectangle(0.0f, 0.0f, width, height),
                             true) == keseOK) {
                mSurface->Dereference();
                mSurface = both;
                both->Reference();
            }
        }
    }
    std::swap(mBackground, mLastBackground);
}

void RTSMouse::FUN_00510dad()
{
    if (mPosition.GetX() < mBounds.GetLeft())
        mPosition.SetX(mBounds.GetLeft());
    else if (mPosition.GetX() >= mBounds.GetRight())
        mPosition.SetX(mBounds.GetRight() - 1.0f);
    if (mPosition.GetY() < mBounds.GetTop())
        mPosition.SetY(mBounds.GetTop());
    else if (mPosition.GetY() >= mBounds.GetBottom())
        mPosition.SetY(mBounds.GetBottom() - 1.0f);
}

S32 RTSMouse::FUN_00510e04()
{
    for (U32 i = 0; i < kMousePointerCount; ++i) {
        if (mPointers[i] != NULL) {
            mPointers[i]->Dereference();
            mPointers[i] = NULL;
        }
    }
    if (mBackground1.mSurface != NULL) {
        mBackground1.mSurface->Dereference();
        mBackground1.mSurface = NULL;
    }
    if (mBackground2.mSurface != NULL) {
        mBackground2.mSurface->Dereference();
        mBackground2.mSurface = NULL;
    }
    if (mSurface != NULL) {
        mSurface->Dereference();
        mSurface = NULL;
    }
    return keseOK;
}

void RTSMouse::FUN_00510e5d()
{
    GE2DPoint moved;
    float speedX = mBounds.GetWidth() / mUnknown90 * mUnknown88;
    float speedY = mBounds.GetHeight() / mUnknown8c * mUnknown88;
    ISEntity *horizontal;
    ISEntity *vertical;
    ISEntity *wheel;

    gISMouse->GetEntity(0, horizontal);
    gISMouse->GetEntity(1, vertical);
    gISMouse->GetEntity(2, wheel);
#ifdef PORT
    float place[2];
    InputHoldPointer(mUnknowna4);
    if (InputGetPointer(place[0], place[1])) {
        if (!mUnknowna4) {
            mPosition = GE2DPoint(place[0], place[1]);
            FUN_00510dad();
        }
    } else
#endif
    if (!mUnknowna4) {
        S32 x = horizontal->GetNormalizedValue();
        S32 y = vertical->GetNormalizedValue();

        if (x != 0 || y != 0) {
            if (x != 0) {
                if (UMAbs(x) < DAT_008a84a0) {
                    DAT_008a84a0 = UMAbs(x);
                    ESDebugOut("!MinXValue now %d\n", DAT_008a84a0);
                }
                KEPT by = x;
                moved.SetX(by * (speedX + 0.0625f) * 4.0f / DAT_008a84a0);
            }
            if (y != 0) {
                if (UMAbs(y) < DAT_008a84a4) {
                    DAT_008a84a4 = UMAbs(y);
                    ESDebugOut("!MinYValue now %d\n", DAT_008a84a4);
                }
                KEPT by = y;
                moved.SetY(by * (speedY + 0.0625f) * 4.0f / DAT_008a84a4);
            }
            mPosition += moved;
            FUN_00510dad();
        }
    }
    if (wheel != NULL)
        mWheel = wheel->GetValue();
    else
        mWheel = 0;
}

void RTSMouse::FUN_0053a0ce(const GERectangle &bounds)
{
    mBounds = bounds;
    FUN_00510dad();
}
