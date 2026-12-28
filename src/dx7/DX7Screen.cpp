// DX7Screen: a monitor, with the DirectDraw of its graphics card.
#include "DX7Screen.h"

#include "DX7Surface.h"
#include "MonitorInfo.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GEWindow.h"
#include "../lle/UFloat.h"
#include "../lle/UShutdown.h"

#include <string.h>

#include <algorithm>

#define TEST_WINDOW_CLASS "TestWindowClass"
#define CAPTURE_EXCLUSIVE (DDSCL_FULLSCREEN | DDSCL_ALLOWREBOOT | DDSCL_EXCLUSIVE | DDSCL_MULTITHREADED)
#define VIDEO_MEMORY (DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM)

std::vector<DX7Screen *> DX7Screen::sScreens;
U32 DX7Screen::sScreensCaptured = 0;
bool DX7Screen::sFirstCaptureWasAttachedToDesktop = false;

// GESurface.h's formats, up to the depths, as DirectDraw describes them. The
// name is ours.
static struct PixelFormat {
    U32 flags;
    U32 fourCC;
    U32 bitCount;
    U32 redMask;
    U32 greenMask;                  // a depth's bits, too
    U32 blueMask;
    U32 alphaMask;
} sPixelFormats[] = {
    { DDPF_RGB | DDPF_ALPHAPIXELS, 0, 32, 0xff0000, 0xff00, 0xff, 0xff000000 },
    { DDPF_RGB, 0, 32, 0xff0000, 0xff00, 0xff, 0 },
    { DDPF_RGB | DDPF_ALPHAPIXELS, 0, 16, 0xf00, 0xf0, 0xf, 0xf000 },
    { DDPF_RGB | DDPF_ALPHAPIXELS, 0, 16, 0x7c00, 0x3e0, 0x1f, 0x8000 },
    { DDPF_RGB | DDPF_ALPHAPIXELS, 0, 16, 0xf800, 0x7c0, 0x3e, 1 },
    { DDPF_RGB, 0, 16, 0x7c00, 0x3e0, 0x1f, 0 },
    { DDPF_RGB, 0, 16, 0xf800, 0x7c0, 0x3e, 0 },
    { DDPF_RGB, 0, 16, 0xf800, 0x7e0, 0x1f, 0 },
    { DDPF_FOURCC, MAKEFOURCC('D', 'X', 'T', '1'), 0, 0, 0, 0, 0 },
    { DDPF_ZBUFFER, 0, 32, 0, 0xffffffff, 0, 0 },
    { DDPF_ZBUFFER, 0, 24, 0, 0xffffff, 0, 0 },
    { DDPF_ZBUFFER, 0, 16, 0, 0xffff, 0, 0 },
};

DX7Screen::DX7Screen(HMONITOR__ *monitor, IDirectDraw7 *directDraw, const UString &name, bool isAttachedToDesktop,
                     bool sharesPrimary)
{
    mIsFullScreen = false;
    mCanMagFilterSurfaces = false;
    mCanMinFilterSurfaces = false;
    mSharesPrimary = sharesPrimary;
    mMonitor = monitor;
    mIsAttachedToDesktop = isAttachedToDesktop;
    mDirectDraw = directDraw;
    mName = new UString(name);

    DDCAPS7 caps;
    DDSURFACEDESC2 mode;
    memset(&caps, 0, sizeof(caps));
    caps.dwSize = sizeof(caps);
    mDirectDraw->GetCaps(&caps, 0);
    // `|` for `&`: always true
    if (caps.dwFXCaps | DDFXCAPS_BLTARITHSTRETCHY) {
        if ((caps.dwFXCaps | DDFXCAPS_BLTSHRINKX) && (caps.dwFXCaps | DDFXCAPS_BLTSHRINKY))
            mCanMinFilterSurfaces = true;
        if ((caps.dwFXCaps | DDFXCAPS_BLTSTRETCHX) && (caps.dwFXCaps | DDFXCAPS_BLTSTRETCHY))
            mCanMagFilterSurfaces = true;
    }

    mDirectDraw->EnumDisplayModes(0, NULL, &mModes, EnumVideoModeCallback);
    memset(&mode, 0, sizeof(mode));
    mode.dwSize = sizeof(mode);
    mDirectDraw->GetDisplayMode(&mode);
    for (U32 i = 0; i < mModes.size(); i++) {
        if (mModes[i].mWidth == mode.dwWidth && mModes[i].mHeight == mode.dwHeight &&
            mModes[i].mPixelDepth == mode.ddpfPixelFormat.dwRGBBitCount) {
            mCurrentMode = i;
            break;
        }
    }
    Test32BitSupport();
    sScreens.push_back(this);
}

DX7Screen::~DX7Screen()
{
    delete mName;
    std::vector<DX7Screen *>::iterator found = std::find(sScreens.begin(), sScreens.end(), this);
    if (found != sScreens.end())
        sScreens.erase(found);
    mDirectDraw->Release();
}

S32 DX7Screen::Capture(const GEWindow *window, bool isExclusive)
{
    S32 result = keseOK;
    HRESULT error;
    if (isExclusive) {
        if (sScreensCaptured == 0) {
            if (GetAttachedToDesktop()) {
                error = mDirectDraw->SetCooperativeLevel(window->GetOSRepresentation(), DDSCL_SETFOCUSWINDOW);
                if (error == DD_OK)
                    error = mDirectDraw->SetCooperativeLevel(window->GetOSRepresentation(),
                                                             CAPTURE_EXCLUSIVE | DDSCL_SETDEVICEWINDOW);
                if (error == DD_OK) {
                    mIsFullScreen = true;
                    sFirstCaptureWasAttachedToDesktop = true;
                    sScreensCaptured++;
                } else {
                    ESRecordNativeError(error);
                    result = kErrorNative;
                    mIsFullScreen = false;
                }
            } else {
                error = mDirectDraw->SetCooperativeLevel(window->GetOSRepresentation(),
                                                         CAPTURE_EXCLUSIVE);
                if (error == DD_OK) {
                    mIsFullScreen = true;
                    sFirstCaptureWasAttachedToDesktop = false;
                    sScreensCaptured++;
                } else {
                    ESRecordNativeError(error);
                    result = kErrorNative;
                    mIsFullScreen = false;
                }
            }
        } else if (sFirstCaptureWasAttachedToDesktop && GetAttachedToDesktop()) {
            error = mDirectDraw->SetCooperativeLevel(window->GetOSRepresentation(),
                                                     DDSCL_FULLSCREEN | DDSCL_EXCLUSIVE | DDSCL_SETFOCUSWINDOW |
                                                         DDSCL_CREATEDEVICEWINDOW | DDSCL_MULTITHREADED);
            if (error == DD_OK) {
                mIsFullScreen = true;
                sScreensCaptured++;
            } else {
                ESRecordNativeError(error);
                result = kErrorNative;
                mIsFullScreen = false;
            }
        } else
            result = kErrorNotSupported;
    } else {
        if (sScreensCaptured == 0) {
            mIsFullScreen = false;
            error = mDirectDraw->SetCooperativeLevel(window->GetOSRepresentation(),
                                                     DDSCL_NORMAL | DDSCL_MULTITHREADED);
            if (error == DD_OK) {
                sFirstCaptureWasAttachedToDesktop = GetAttachedToDesktop();
                sScreensCaptured++;
            } else {
                ESRecordNativeError(error);
                result = kErrorNative;
            }
        } else if (sFirstCaptureWasAttachedToDesktop && GetAttachedToDesktop()) {
            mIsFullScreen = false;
            error = mDirectDraw->SetCooperativeLevel(window->GetOSRepresentation(),
                                                     DDSCL_NORMAL | DDSCL_MULTITHREADED);
            if (error == DD_OK)
                sScreensCaptured++;
            else {
                ESRecordNativeError(error);
                result = kErrorNative;
            }
        } else
            result = kErrorNotSupported;
    }
    return result;
}

S32 DX7Screen::CreateAWindow(const GE2DPoint &position, U32 width, U32 height, UNCHANGED UString &className,
                             UNCHANGED UString &title, GEWindow *&window, U32 type, GEWindow *parent)
{
    S32 result = keseOK;
    HWND parentWindow = NULL;
    U32 style = WS_POPUP | WS_VISIBLE;
    bool hasMenu = false;
    HWND handle;
    if (type == kWindowFramed) {
        WNDCLASSEX info;
        RECT where;
        info.cbSize = sizeof(info);
        GetClassInfoEx(GetInstance(), className, &info);
        if (info.lpszMenuName != NULL)
            hasMenu = true;
        where.left = URound(position.GetX());
        where.top = URound(position.GetY());
        where.right = URound(position.GetX() + width);
        where.bottom = URound(position.GetY() + height);
        AdjustWindowRect(&where, WS_OVERLAPPEDWINDOW, hasMenu);
        handle = CreateWindowEx(0, className, title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, URound(position.GetX()),
                                URound(position.GetY()), where.right - where.left, where.bottom - where.top, NULL,
                                NULL, GetInstance(), NULL);
    } else {
        if (parent != NULL) {
            parentWindow = parent->GetOSRepresentation();
            style = WS_POPUP | WS_CHILD | WS_VISIBLE;
        }
        handle = CreateWindowEx(WS_EX_TOPMOST, className, title, style, URound(position.GetX()),
                                URound(position.GetY()), width, height, parentWindow, NULL, GetInstance(), NULL);
    }
    if (handle != NULL)
        window = new GEWindow(handle, width, height, type, true);
    else {
        ESRecordNativeError(GetLastError());
        ESGetNativeError();
        result = kErrorNative;
    }
    return result;
}

S32 DX7Screen::CreateSurface(GESurfaceDescription &description, GESurface **surface)
{
    GESurfaceDescription level = description;
    IDirectDrawSurface7 *made = NULL;
    IDirectDrawSurface7 *attached = NULL;
    S32 result = keseOK;
    HRESULT error;
    *surface = NULL;
    if (description.mType == kSurfaceDepth) {
        if (description.mPixelFormat == kPixelFormatShallowestZ) {
            description.mPixelFormat = kPixelFormatZ16;
            result = CreateSurface(description, surface);
            if (result == keseOK)
                description.mPixelDepth = 16;
            else {
                description.mPixelFormat = kPixelFormatZ24;
                result = CreateSurface(description, surface);
                if (result == keseOK)
                    description.mPixelDepth = 24;
                else {
                    description.mPixelFormat = kPixelFormatZ32;
                    result = CreateSurface(description, surface);
                    description.mPixelDepth = 32;
                }
            }
        } else if (description.mPixelFormat == kPixelFormatDeepestZ) {
            description.mPixelFormat = kPixelFormatZ32;
            result = CreateSurface(description, surface);
            if (result == keseOK)
                description.mPixelDepth = 32;
            else {
                description.mPixelFormat = kPixelFormatZ24;
                result = CreateSurface(description, surface);
                if (result == keseOK)
                    description.mPixelDepth = 24;
                else {
                    description.mPixelFormat = kPixelFormatZ16;
                    result = CreateSurface(description, surface);
                    description.mPixelDepth = 16;
                }
            }
        }
    }
    if (result == keseOK && *surface == NULL) {
        U32 flags = description.mIsTransparencyEnabled ? DDSD_CKSRCBLT : 0;
        DDSURFACEDESC2 wanted;
        memset(&wanted, 0, sizeof(wanted));
        wanted.dwSize = sizeof(wanted);
        wanted.dwWidth = description.mWidth;
        wanted.dwHeight = description.mHeight;
        wanted.ddpfPixelFormat.dwSize = sizeof(wanted.ddpfPixelFormat);
        wanted.ddpfPixelFormat.dwFlags = sPixelFormats[description.mPixelFormat].flags;
        wanted.ddpfPixelFormat.dwFourCC = sPixelFormats[description.mPixelFormat].fourCC;
        wanted.ddpfPixelFormat.dwRGBBitCount = sPixelFormats[description.mPixelFormat].bitCount;
        wanted.ddpfPixelFormat.dwRBitMask = sPixelFormats[description.mPixelFormat].redMask;
        wanted.ddpfPixelFormat.dwGBitMask = sPixelFormats[description.mPixelFormat].greenMask;
        wanted.ddpfPixelFormat.dwBBitMask = sPixelFormats[description.mPixelFormat].blueMask;
        wanted.ddpfPixelFormat.dwRGBAlphaBitMask = sPixelFormats[description.mPixelFormat].alphaMask;
        switch (description.mType) {
        case kSurfacePrimary:
            wanted.dwFlags = flags | DDSD_CAPS;
            if (description.mIs3DRenderable)
                wanted.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | VIDEO_MEMORY | DDSCAPS_3DDEVICE;
            else
                wanted.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | VIDEO_MEMORY;
            break;
        case kSurfaceOffscreen:
            wanted.dwFlags = flags | DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
            if (description.mIs3DRenderable)
                wanted.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | VIDEO_MEMORY | DDSCAPS_3DDEVICE;
            else
                wanted.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | VIDEO_MEMORY;
            break;
        case kSurfacePrimaryFlipping:
            wanted.dwFlags = flags | DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
            if (description.mIs3DRenderable)
                wanted.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | VIDEO_MEMORY | DDSCAPS_COMPLEX | DDSCAPS_FLIP | DDSCAPS_3DDEVICE;
            else
                wanted.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | VIDEO_MEMORY | DDSCAPS_COMPLEX | DDSCAPS_FLIP;
            wanted.dwBackBufferCount = description.mBackBufferCount;
            break;
        case kSurfaceDepth:
            wanted.dwFlags = flags | DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
            wanted.ddsCaps.dwCaps = DDSCAPS_ZBUFFER | VIDEO_MEMORY;
            break;
        case kSurfacePlain:
            wanted.dwFlags = flags | DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
            if (description.mIs3DRenderable)
                wanted.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY | DDSCAPS_3DDEVICE;
            else
                wanted.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY;
            break;
        case kSurfaceTexture:
            wanted.dwFlags = flags | DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
            if (description.mIs3DRenderable) {
                wanted.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_3DDEVICE | VIDEO_MEMORY;
                wanted.ddsCaps.dwCaps2 = description.mVolatility != 0 ? DDSCAPS2_HINTSTATIC : DDSCAPS2_HINTDYNAMIC;
            } else {
                wanted.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
                wanted.ddsCaps.dwCaps2 = description.mVolatility != 0 ? DDSCAPS2_TEXTUREMANAGE | DDSCAPS2_HINTSTATIC
                                                                      : DDSCAPS2_TEXTUREMANAGE | DDSCAPS2_HINTDYNAMIC;
            }
            break;
        case kSurfaceMipMappedTexture:
            wanted.dwFlags = flags | DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_MIPMAPCOUNT;
            if (description.mIs3DRenderable)
                wanted.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_MIPMAP | DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE;
            else
                wanted.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_MIPMAP | DDSCAPS_COMPLEX;
            wanted.ddsCaps.dwCaps2 = description.mVolatility != 0 ? DDSCAPS2_TEXTUREMANAGE | DDSCAPS2_HINTSTATIC
                                                                      : DDSCAPS2_TEXTUREMANAGE | DDSCAPS2_HINTDYNAMIC;
            wanted.dwMipMapCount = description.mMipLevelCount;
            break;
        }
        error = mDirectDraw->CreateSurface(&wanted, &made, NULL);
        if (error == DD_OK) {
            DX7Surface *current = new DX7Surface(made, description, this);
            *surface = current;
            if (description.mType == kSurfacePrimaryFlipping) {
                DDSCAPS2 caps;
                description.mType = kSurfaceBackBuffer;
                memset(&caps, 0, sizeof(caps));
                caps.dwCaps = DDSCAPS_FLIP;
                current = (DX7Surface *)*surface;
                for (U32 i = 0; i < description.mBackBufferCount; i++) {
                    current->mSurface->GetAttachedSurface(&caps, &attached);
                    current->mAttachedSurfaces.push_back(new DX7Surface(attached, description, this));
                    current = (DX7Surface *)current->mAttachedSurfaces[0];
                }
            } else if (description.mType == kSurfaceMipMappedTexture) {
                DDSCAPS2 caps;
                memset(&caps, 0, sizeof(caps));
                caps.dwCaps = DDSCAPS_MIPMAP;
                current = (DX7Surface *)*surface;
                for (U32 i = 0; i < description.mMipLevelCount - 1; i++) {
                    current->mSurface->GetAttachedSurface(&caps, &attached);
                    level.mWidth >>= 1;
                    level.mHeight >>= 1;
                    current->mAttachedSurfaces.push_back(new DX7Surface(attached, level, this));
                    current = (DX7Surface *)current->mAttachedSurfaces[0];
                }
            }
        } else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    }
    return result;
}

HRESULT CALLBACK DX7Screen::EnumTextureFormatCallback(DDPIXELFORMAT *format, void *isSupported)
{
    HRESULT result = D3DENUMRET_OK;
    if (format->dwRGBBitCount == 32 && (format->dwRGBAlphaBitMask & 0xff000000) > 0 && (format->dwRBitMask & 0xff0000) > 0 &&
        (format->dwGBitMask & 0xff00) > 0 && (format->dwBBitMask & 0xff) > 0) {
        *(bool *)isSupported = true;
        result = D3DENUMRET_CANCEL;
    }
    return result;
}

BOOL CALLBACK DX7Screen::EnumVideoModeCallback(DDSURFACEDESC2 *description, void *modes)
{
    GEVideoMode mode;
    mode.mWidth = description->dwWidth;
    mode.mHeight = description->dwHeight;
    mode.mRefreshRate = description->dwRefreshRate;
    mode.mPixelDepth = description->ddpfPixelFormat.dwRGBBitCount;
    mode.mPixelFormat = kPixelFormatUnknown;
    for (U32 i = 0; i < sizeof(sPixelFormats) / sizeof(sPixelFormats[0]); i++) {
        if (sPixelFormats[i].bitCount == description->ddpfPixelFormat.dwRGBBitCount &&
            sPixelFormats[i].redMask == description->ddpfPixelFormat.dwRBitMask &&
            sPixelFormats[i].greenMask == description->ddpfPixelFormat.dwGBitMask &&
            sPixelFormats[i].blueMask == description->ddpfPixelFormat.dwBBitMask &&
            sPixelFormats[i].alphaMask == description->ddpfPixelFormat.dwRGBAlphaBitMask) {
            mode.mPixelFormat = i;
            break;
        }
    }
    ((std::vector<GEVideoMode> *)modes)->push_back(mode);
    return DDENUMRET_OK;
}

const GERectangle &DX7Screen::GetDesktopRectangle()
{
    MonitorInfo info;
    switch (UGetOSType()) {
    case kOSWindows95:
        mDesktopRectangle.SetTop(0.0f);
        mDesktopRectangle.SetLeft(0.0f);
        mDesktopRectangle.SetRight((float)DX7Screen::GetCurrentMode().mWidth);
        mDesktopRectangle.SetBottom((float)DX7Screen::GetCurrentMode().mHeight);
        break;
    case kOSWindows98:
    case kOSWindows2000:
        info.cbSize = sizeof(info);
        if (GetInfoOfMonitor(mMonitor, &info)) {
            mDesktopRectangle = info.rcMonitor;
        } else {
            mDesktopRectangle.SetTop(0.0f);
            mDesktopRectangle.SetLeft(0.0f);
            mDesktopRectangle.SetRight((float)DX7Screen::GetCurrentMode().mWidth);
            mDesktopRectangle.SetBottom((float)DX7Screen::GetCurrentMode().mHeight);
        }
        break;
    }
    return mDesktopRectangle;
}

S32 DX7Screen::Release(const GEWindow *window)
{
    S32 result = keseOK;
    HRESULT error = mDirectDraw->SetCooperativeLevel(window->GetOSRepresentation(), DDSCL_NORMAL);
    if (error == DD_OK) {
        mIsFullScreen = false;
        sScreensCaptured--;
    } else {
        ESRecordNativeError(error);
        result = kErrorNative;
    }
    return result;
}

S32 DX7Screen::RestoreAllSurfaces()
{
    S32 result = keseOK;
    if (mDirectDraw->TestCooperativeLevel() == DD_OK) {
        HRESULT error = mDirectDraw->RestoreAllSurfaces();
        if (error != DD_OK) {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    } else {
        result = kErrorNative;
        Sleep(100);
    }
    return result;
}

S32 DX7Screen::SetMode(U32 index)
{
    S32 result = keseOK;
    if (mIsFullScreen == true) {
        HRESULT error = mDirectDraw->SetDisplayMode(mModes[index].mWidth, mModes[index].mHeight,
                                                    sPixelFormats[mModes[index].mPixelFormat].bitCount,
                                                    mModes[index].mRefreshRate, 0);
        if (error == DD_OK)
            mCurrentMode = index;
        else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
        mCurrentMode = index;
    }
    return result;
}

void DX7Screen::Test32BitSupport()
{
    GESurfaceDescription description;
    IDirect3D7 *direct3D = NULL;
    IDirect3DDevice7 *device = NULL;
    GESurface *target = NULL;
    GESurface *texture = NULL;
    GEWindow *window = NULL;

    WNDCLASSEX windowClass;
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = TestWindowProc;
    windowClass.cbClsExtra = 0;
    windowClass.cbWndExtra = 0;
    windowClass.hInstance = GetInstance();
    windowClass.hIcon = NULL;
    windowClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    windowClass.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    windowClass.lpszMenuName = NULL;
    windowClass.lpszClassName = TEST_WINDOW_CLASS;
    windowClass.hIconSm = NULL;
    RegisterClassEx(&windowClass);

    S32 result = CreateAWindow(GE2DPoint(0.0f, 0.0f), 16, 16, UString(TEST_WINDOW_CLASS), UString(""), window,
                               kWindowPlain, NULL);
    if (result == keseOK) {
        if (Capture(window, false) == keseOK) {
            U32 mode;
            for (mode = 0; mode < GetModeCount(); mode++) {
                if (GetMode(mode).mWidth == 800 && GetMode(mode).mHeight == 600 && GetMode(mode).mPixelDepth == 16)
                    break;
            }
            description.mWidth = 2;
            description.mHeight = 2;
            description.mType = kSurfaceOffscreen;
            description.mPixelFormat = GetMode(mode).mPixelFormat;
            description.mPixelDepth = GetMode(mode).mPixelDepth;
            description.mVolatility = 0;
            description.mBackBufferCount = 0;
            description.mMipLevelCount = 0;
            description.mIs3DRenderable = true;
            description.mIsTransparencyEnabled = false;
            if (CreateSurface(description, &target) == keseOK && target != NULL) {
                DX7Surface *surface = dynamic_cast<DX7Surface *>(target);
                if (mDirectDraw->QueryInterface(IID_IDirect3D7, (void **)&direct3D) == DD_OK) {
                    if (direct3D->CreateDevice(IID_IDirect3DHALDevice, *surface, &device) == D3D_OK) {
                        D3DDEVICEDESC7 caps;
                        device->GetCaps(&caps);
                        mSupports32BitDevice = (caps.dwDeviceRenderBitDepth & DDBD_32) > 0;
                        mSupports32BitTexture = false;
                        device->EnumTextureFormats(EnumTextureFormatCallback, &mSupports32BitTexture);
                        if (mSupports32BitTexture) {
                            description.mWidth = 16;
                            description.mHeight = 16;
                            description.mPixelDepth = 32;
                            description.mPixelFormat = kPixelFormatA8R8G8B8;
                            description.mType = kSurfaceTexture;
                            description.mVolatility = 1;
                            description.mBackBufferCount = 0;
                            description.mMipLevelCount = 0;
                            description.mIs3DRenderable = false;
                            description.mIsTransparencyEnabled = false;
                            if (CreateSurface(description, &texture) == keseOK && texture != NULL)
                                texture->Dereference();
                            else
                                mSupports32BitTexture = false;
                        }
                        device->Release();
                    } else {
                        mSupports32BitDevice = false;
                        mSupports32BitTexture = false;
                    }
                    direct3D->Release();
                } else {
                    mSupports32BitDevice = false;
                    mSupports32BitTexture = false;
                }
                target->Dereference();
            } else {
                mSupports32BitDevice = false;
                mSupports32BitTexture = false;
            }
            Release(window);
        } else {
            mSupports32BitDevice = false;
            mSupports32BitTexture = false;
        }
        delete window;
    } else {
        mSupports32BitDevice = false;
        mSupports32BitTexture = false;
    }
    UnregisterClass(TEST_WINDOW_CLASS, GetInstance());
}

LRESULT CALLBACK DX7Screen::TestWindowProc(HWND__ *window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return DefWindowProc(window, message, wParam, lParam);
}
