#include "Screen.h"

#include "Surface.h"

#include "../../src/common/Platform.h"
#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/GEWindow.h"
#include "../../src/lle/UFloat.h"

// The modes that the game's settings offer; what the monitor really has is the window's business.
static const U32 kSizes[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 1024 }, { 1600, 1200 } };

static const U32 kDepthCount = 2;

RenderScreen::RenderScreen() : mName("Screen")
{
    static const U32 kDepths[kDepthCount] = { 16, 32 };
    mCurrentMode = 0;
    mIsFullScreen = false;
    for (U32 i = 0; i < kDepthCount; i++) {
        for (U32 j = 0; j < sizeof(kSizes) / sizeof(kSizes[0]); j++) {
            GEVideoMode mode;
            mode.mWidth = kSizes[j][0];
            mode.mHeight = kSizes[j][1];
            mode.mRefreshRate = 60;
            mode.mPixelDepth = kDepths[i];
            mode.mPixelFormat = kDepths[i] == 16 ? kPixelFormatR5G6B5 : kPixelFormatX8R8G8B8;
            if (mode.mWidth == 1024 && mode.mPixelDepth == 32)
                mCurrentMode = (U32)mModes.size();
            mModes.push_back(mode);
        }
    }
    mUsualModeCount = (U32)mModes.size();
}

void RenderScreen::SetOwnSize(U32 width, U32 height)
{
    mModes.resize(mUsualModeCount + kDepthCount);
    for (U32 i = 0; i < kDepthCount; i++) {
        mModes[mUsualModeCount + i] = mModes[i * mUsualModeCount / kDepthCount];
        mModes[mUsualModeCount + i].mWidth = width;
        mModes[mUsualModeCount + i].mHeight = height;
    }
}

S32 RenderScreen::Capture(const GEWindow *, bool isExclusive)
{
    mIsFullScreen = isExclusive;
    return keseOK;
}

S32 RenderScreen::Release(const GEWindow *)
{
    mIsFullScreen = false;
    return keseOK;
}

S32 RenderScreen::RestoreAllSurfaces() { return keseOK; }

S32 RenderScreen::SetMode(U32 index)
{
    if (mIsFullScreen)
        mCurrentMode = index;
    return keseOK;
}

const GERectangle &RenderScreen::GetDesktopRectangle()
{
    mDesktopRectangle.SetTop(0.0f);
    mDesktopRectangle.SetLeft(0.0f);
    mDesktopRectangle.SetRight((float)GetCurrentMode().mWidth);
    mDesktopRectangle.SetBottom((float)GetCurrentMode().mHeight);
    return mDesktopRectangle;
}

S32 RenderScreen::CreateAWindow(const GE2DPoint &position, U32 width, U32 height, UNCHANGED UString &className,
                                UNCHANGED UString &title, GEWindow *&window, U32 type, GEWindow *parent)
{
    HWND made = CreateWindowEx(0, className, title, type == kWindowFramed ? WS_OVERLAPPEDWINDOW | WS_VISIBLE : WS_POPUP | WS_VISIBLE,
                               URound(position.GetX()), URound(position.GetY()), width, height,
                               parent != NULL ? parent->GetOSRepresentation() : NULL, NULL, GetInstance(), NULL);
    if (made == NULL)
        return kErrorNative;
    window = new GEWindow(made, width, height, type, true);
    return keseOK;
}

static U32 DepthOf(U32 format)
{
    switch (format) {
    case kPixelFormatA8R8G8B8: case kPixelFormatX8R8G8B8: case kPixelFormatZ32: return 32;
    case kPixelFormatZ24: return 24;
    case kPixelFormatDXT1: return 0;
    default: return 16;
    }
}

S32 RenderScreen::CreateSurface(GESurfaceDescription &description, GESurface **surface)
{
    *surface = NULL;
    if (description.mType == kSurfaceDepth) {
        if (description.mPixelFormat == kPixelFormatShallowestZ)
            description.mPixelFormat = kPixelFormatZ16;
        else if (description.mPixelFormat == kPixelFormatDeepestZ)
            description.mPixelFormat = kPixelFormatZ32;
    }
    U32 depth = DepthOf(description.mPixelFormat);
    if (depth == 0 || description.mPixelFormat >= kPixelFormatUnknown)
        return kErrorNotSupported;
    description.mPixelDepth = depth;
    if (description.mType == kSurfacePrimary || description.mType == kSurfacePrimaryFlipping) {
        description.mWidth = GetCurrentMode().mWidth;
        description.mHeight = GetCurrentMode().mHeight;
    }
    GESurfaceDescription each = description;
    if (description.mType == kSurfacePrimaryFlipping)
        description.mType = each.mType = kSurfaceBackBuffer;
    RenderSurface *current = new RenderSurface(description, this);
    *surface = current;
    // each is attached to the one before it
    U32 more = description.mType == kSurfaceBackBuffer ? description.mBackBufferCount
        : description.mType == kSurfaceMipMappedTexture && description.mMipLevelCount > 0 ? description.mMipLevelCount - 1 : 0;
    for (U32 i = 0; i < more; i++) {
        if (description.mType == kSurfaceMipMappedTexture) {
            each.mWidth = each.mWidth > 1 ? each.mWidth >> 1 : 1;
            each.mHeight = each.mHeight > 1 ? each.mHeight >> 1 : 1;
        }
        RenderSurface *next = new RenderSurface(each, this);
        current->AttachSurface(next);
        next->Dereference();
        current = next;
    }
    return keseOK;
}
