// DX7Rasterizer: the renderer (GERasterizer.h) on Direct3D 7. This is its
// start and its states; DX7Draw....cpp draw.
#include "DX7Rasterizer.h"

#include "DX7Inlining.h"
#include "DX7Movie.h"
#include "DX7PolygonArray.h"
#include "DX7Rounding.h"
#include "DX7Screen.h"
#include "DX7StandardVertexArray.h"
#include "DX7StdColorVertexArray.h"
#include "DX7Surface.h"
#include "MonitorInfo.h"

#include "../lle/ErrorSystem.h"
#include "../lle/GELight.h"
#include "../lle/GETextureManager.h"
#include "../lle/TMTimer.h"
#include "../lle/UFloat.h"
#include "../lle/UShutdown.h"

#include <float.h>
#include <string.h>

#define SOURCE "C:\\SSSI Development\\Low-Level Engine\\Graphics Engine\\DX7 Display Plug-ins\\Common\\DX7Rasterizer.cpp"
#define STATISTICS_FRAMES 12

// items[index], where the plug-in's compiler inlines a call more than ours
// (docs/DECOMPILING.md)
#define AT(items, index) (*((items).begin() + (index)))

static DX7Rasterizer *sEnumeratingRasterizer;      // whose screens are found now
S32 DX7Rasterizer::sLights[MAX_LIGHTS];

// Without optimization, a hash of the locals' names decides their places on the
// stack (docs/DECOMPILING.md): the names here are chosen for that.
#pragma optimize("", off)

HRESULT CALLBACK FindHardwareDevice(char *, char *, D3DDEVICEDESC7 *description, void *parameter)
{
    bool *found = (bool *)parameter;
    HRESULT result = D3DENUMRET_OK;
    bool isHardware = (description->dwDevCaps & D3DDEVCAPS_HWRASTERIZATION) == D3DDEVCAPS_HWRASTERIZATION;
    if (isHardware) {
        *found = true;
        result = D3DENUMRET_CANCEL;
    }
    return result;
}

BOOL CALLBACK AddFoundScreen(GUID *guid, char *description, char *, void *parameter)
{
    U32 *count = (U32 *)parameter;
    bool sharesPrimary = guid == NULL;
    IDirectDraw7 *theDirectDraw;
    bool isAttached = guid == NULL;
    DDCAPS7 theCaps;
    HRESULT ddError;
    DX7Screen *screen;
    *count = *count + 1;
    ddError = DirectDrawCreateEx(guid, (void **)&theDirectDraw, IID_IDirectDraw7, NULL);
    if (ddError == DD_OK) {
        theCaps.dwSize = sizeof(theCaps);
        ddError = theDirectDraw->GetCaps(&theCaps, NULL);
        if (ddError == DD_OK) {
            if ((theCaps.dwCaps & DDCAPS_3D) == DDCAPS_3D) {
                screen = new DX7Screen(NULL, theDirectDraw, description, sharesPrimary, isAttached);
                if (!sEnumeratingRasterizer->GetIsScreenValid(screen))  // sic (docs/BUGS.md)
                    sEnumeratingRasterizer->AddValidScreen(screen);
                else
                    delete screen;
            } else
                theDirectDraw->Release();
        } else {
            ESRecordNativeError(ddError);
            theDirectDraw->Release();
        }
    } else
        ESRecordNativeError(ddError);
    return DDENUMRET_OK;
}

BOOL CALLBACK AddFoundScreenOfMonitor(GUID *guid, char *description, char *, void *parameter,
                                             HMONITOR__ *monitor)
{
    U32 *count = (U32 *)parameter;
    bool sharesPrimary = (guid == NULL && monitor == NULL) || monitor != NULL;
    IDirectDraw7 *theDirectDraw;
    bool isAttached;
    DDCAPS7 theCaps;
    MonitorInfo info;
    HRESULT ddError;
    DX7Screen *screen;
    info.cbSize = sizeof(info);
    if (GetInfoOfMonitor(monitor, &info))
        isAttached = (info.dwFlags & MONITORINFOF_PRIMARY) == MONITORINFOF_PRIMARY;
    else
        isAttached = guid == NULL;
    *count = *count + 1;
    ddError = DirectDrawCreateEx(guid, (void **)&theDirectDraw, IID_IDirectDraw7, NULL);
    if (ddError == DD_OK) {
        theCaps.dwSize = sizeof(theCaps);
        ddError = theDirectDraw->GetCaps(&theCaps, NULL);
        if (ddError == DD_OK) {
            if ((theCaps.dwCaps & DDCAPS_3D) == DDCAPS_3D) {
                screen = new DX7Screen(NULL, theDirectDraw, description, sharesPrimary, isAttached);
                if (sEnumeratingRasterizer->GetIsScreenValid(screen))
                    sEnumeratingRasterizer->AddValidScreen(screen);
                else
                    delete screen;
            } else
                theDirectDraw->Release();
        } else {
            ESRecordNativeError(ddError);
            theDirectDraw->Release();
        }
    } else
        ESRecordNativeError(ddError);
    return DDENUMRET_OK;
}

#pragma optimize("", on)

DX7Rasterizer::DX7Rasterizer(const UString &name) : GERasterizer(name)
{
    mDebugColor = 0xff000040;
}

DX7Rasterizer::~DX7Rasterizer()
{
}

#pragma optimize("", off)

S32 DX7Rasterizer::ActivateRasterizer()
{
    S32 result;
    HRESULT error = DD_OK;
    U32 count = 0;
    U32 osType = UGetOSType();
    FindMonitorFunctions(osType);
    sEnumeratingRasterizer = this;
    switch (osType) {
    case kOSWindows95:
        error = DirectDrawEnumerateA(AddFoundScreen, &count);
        break;
    case kOSWindows98:
    case kOSWindows2000:
        error = DirectDrawEnumerateExA(AddFoundScreenOfMonitor, &count,
                                       DDENUM_ATTACHEDSECONDARYDEVICES | DDENUM_DETACHEDSECONDARYDEVICES |
                                           DDENUM_NONDISPLAYDEVICES);
        break;
    }
    sEnumeratingRasterizer = NULL;
    if (error == DD_OK) {
        sActiveRasterizer = this;
        result = keseOK;
    } else {
        ESRecordNativeError(error);
        result = kErrorNative;
    }
    return result;
}

#pragma optimize("", on)

S32 DX7Rasterizer::ActivateRenderingSurface(U32 screen, GETextureManager *manager, GEWindow *window, U32 width,
                                            U32 height)
{
    GESurfaceDescription description;
    GESurface *surface = NULL;
    Screen *theState = mScreens[screen];
    GEScreen *theScreen = theState->mScreen;
    GEVideoMode mode = theScreen->GetCurrentMode();
    S32 result;
    U32 theVideoModeIndex;
    for (theVideoModeIndex = 0; theVideoModeIndex < theScreen->GetModeCount(); theVideoModeIndex++) {
        if (theScreen->GetMode(theVideoModeIndex).mPixelDepth == mode.mPixelDepth)
            break;
    }
    ES_VERIFY_AT(SOURCE, 399, theVideoModeIndex < theScreen->GetModeCount());
    mode = theScreen->GetMode(theVideoModeIndex);
    description.mType = kSurfaceOffscreen;
    description.mWidth = width;
    description.mHeight = height;
    description.mPixelFormat = mode.mPixelFormat;
    description.mPixelDepth = mode.mPixelDepth;
    description.mVolatility = 0;
    description.mBackBufferCount = 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = true;
    description.mIsTransparencyEnabled = false;
    result = theScreen->CreateSurface(description, &surface);
    if (result == keseOK) {
        result = ActivateTheScreen(screen, surface, surface, manager, window);
        if (result == keseOK) {
            theScreen->SetTextureManager(manager);
            manager->SetScreen(theScreen);
            theState->mPrimarySurface = surface;
            theState->mSecondarySurface = surface;
            theState->mTexture = NULL;
            theState->mRenderTarget = NULL;
            theState->mWindow = window;
            theState->mIsActivated = true;
            SetRenderTarget(surface, screen);
            surface->Reference();
        } else
            surface->Dereference();
    }
    if (result != keseOK) {
        for (theVideoModeIndex = 0; theVideoModeIndex < theScreen->GetModeCount(); theVideoModeIndex++) {
            if (theScreen->GetMode(theVideoModeIndex).mPixelDepth == 16)
                break;
        }
        ES_VERIFY_AT(SOURCE, 0x1d4, theVideoModeIndex < theScreen->GetModeCount());
        mode = theScreen->GetMode(theVideoModeIndex);
        description.mType = kSurfaceOffscreen;
        description.mWidth = width;
        description.mHeight = height;
        description.mPixelFormat = mode.mPixelFormat;
        description.mPixelDepth = mode.mPixelDepth;
        description.mVolatility = 0;
        description.mBackBufferCount = 0;
        description.mMipLevelCount = 0;
        description.mIs3DRenderable = true;
        description.mIsTransparencyEnabled = false;
        result = theScreen->CreateSurface(description, &surface);
        if (result == keseOK) {
            result = ActivateTheScreen(screen, surface, surface, manager, window);
            if (result == keseOK) {
                theScreen->SetTextureManager(manager);
                manager->SetScreen(theScreen);
                theState->mPrimarySurface = surface;
                theState->mSecondarySurface = surface;
                theState->mTexture = NULL;
                theState->mRenderTarget = NULL;
                theState->mWindow = window;
                theState->mIsActivated = true;
                SetRenderTarget(surface, screen);
                surface->Reference();
            } else
                surface->Dereference();
        }
    }
    return result;
}

S32 DX7Rasterizer::ActivateScreen(U32 screen, GETextureManager *manager, GEWindow *window, U32 backBufferCount,
                                  bool hasZBuffer, U32 zBufferFormat)
{
    GESurfaceDescription description;
    GESurface *primary = NULL;
    bool ownsSecondary = false;
    GESurface *secondary = NULL;
    GESurface *zBuffer = NULL;
    S32 result;
    Screen *theState = mScreens[screen];
    GEScreen *theScreen = theState->mScreen;
    GEVideoMode mode = theScreen->GetCurrentMode();
    if (theScreen->GetIsFullScreen()) {
        description.mWidth = mode.mWidth;
        description.mType = backBufferCount > 0 ? kSurfacePrimaryFlipping : kSurfacePrimary;
        description.mHeight = mode.mHeight;
        description.mPixelFormat = mode.mPixelFormat;
        description.mPixelDepth = mode.mPixelDepth;
        description.mVolatility = 0;
        description.mBackBufferCount = backBufferCount;
        description.mMipLevelCount = 0;
        description.mIsTransparencyEnabled = false;
        description.mIs3DRenderable = true;
        result = theScreen->CreateSurface(description, &primary);
        if (backBufferCount > 0)
            secondary = primary->GetAttachedSurface(0);
        if (hasZBuffer) {
            description.mWidth = mode.mWidth;
            description.mType = kSurfaceDepth;
            description.mHeight = mode.mHeight;
            description.mPixelFormat = zBufferFormat;
            description.mVolatility = 0;
            description.mBackBufferCount = 0;
            description.mMipLevelCount = 0;
            description.mIsTransparencyEnabled = false;
            description.mPixelDepth = zBufferFormat == kPixelFormatZ32 ? 32 : 16;
            description.mIs3DRenderable = true;
            theScreen->CreateSurface(description, &zBuffer);
            if (secondary != NULL)
                result = secondary->AttachSurface(zBuffer);
            else
                result = primary->AttachSurface(zBuffer);
            zBuffer->Dereference();
        }
    } else {
        description.mWidth = mode.mWidth;
        description.mType = kSurfacePrimary;
        description.mHeight = mode.mHeight;
        description.mPixelFormat = mode.mPixelFormat;
        description.mPixelDepth = mode.mPixelDepth;
        description.mVolatility = 0;
        description.mBackBufferCount = 0;
        description.mMipLevelCount = 0;
        description.mIsTransparencyEnabled = false;
        description.mIs3DRenderable = true;
        result = theScreen->CreateSurface(description, &primary);
        if (backBufferCount == 1) {
            description.mWidth = window->GetWidth();
            description.mHeight = window->GetHeight();
            description.mType = kSurfaceOffscreen;
            description.mPixelFormat = mode.mPixelFormat;
            description.mPixelDepth = mode.mPixelDepth;
            description.mVolatility = 0;
            description.mBackBufferCount = 0;
            description.mMipLevelCount = 0;
            description.mIsTransparencyEnabled = false;
            description.mIs3DRenderable = true;
            result = theScreen->CreateSurface(description, &secondary);
            ownsSecondary = true;
        }
        if (hasZBuffer) {
            if (secondary != NULL) {
                description.mWidth = window->GetWidth();
                description.mType = kSurfaceDepth;
                description.mHeight = window->GetHeight();
                description.mPixelFormat = zBufferFormat;
                description.mVolatility = 0;
                description.mBackBufferCount = 0;
                description.mMipLevelCount = 0;
                description.mIsTransparencyEnabled = false;
                description.mPixelDepth = zBufferFormat == kPixelFormatZ32 ? 32 : 16;
                description.mIs3DRenderable = true;
                theScreen->CreateSurface(description, &zBuffer);
                result = secondary->AttachSurface(zBuffer);
                zBuffer->Dereference();
            } else {
                description.mWidth = mode.mWidth;
                description.mType = kSurfaceDepth;
                description.mHeight = mode.mHeight;
                description.mPixelFormat = zBufferFormat;
                description.mVolatility = 0;
                description.mBackBufferCount = 0;
                description.mMipLevelCount = 0;
                description.mIsTransparencyEnabled = false;
                description.mPixelDepth = zBufferFormat == kPixelFormatZ32 ? 32 : 16;
                description.mIs3DRenderable = true;
                theScreen->CreateSurface(description, &zBuffer);
                result = primary->AttachSurface(zBuffer);
                zBuffer->Dereference();
            }
        }
    }
    if (result == keseOK)
        result = ActivateTheScreen(screen, primary, secondary, manager, window);
    if (result == keseOK) {
        theScreen->SetTextureManager(manager);
        manager->SetScreen(theScreen);
        theState->mPrimarySurface = primary;
        theState->mSecondarySurface = secondary;
        theState->mTexture = NULL;
        theState->mRenderTarget = NULL;
        theState->mWindow = window;
        theState->mIsActivated = true;
        SetRenderTarget(secondary, screen);
        secondary->Reference();
        if (ownsSecondary)
            secondary->Dereference();
        mScreens[screen]->mAlphaTesting = NO_STATE;
        SetAlphaTesting(0, screen);
        mScreens[screen]->mAlphaTestingCompareState = NO_STATE;
        SetAlphaTestingCompareState(kCompareNever, screen);
        mScreens[screen]->mAlphaTestingRefValue = (float)NO_STATE;
        SetAlphaTestingRefValue(0.0f, screen);
        mScreens[screen]->mAntiAliasing = NO_STATE;
        SetAntiAliasing(0, screen);
        mScreens[screen]->mBlendingSource = NO_STATE;
        mScreens[screen]->mBlendingDestination = NO_STATE;
        SetBlending(kBlendOne, kBlendZero, screen);
        mScreens[screen]->mColorKeying = NO_STATE;
        SetColorKeying(0, screen);
        mCulling = NO_STATE;
        SetCulling(kCullNone);
        mScreens[screen]->mDithering = NO_STATE;
        SetDithering(0, screen);
        mScreens[screen]->mDrawStyle = NO_STATE;
        SetDrawStyle(kDrawSolid, screen);
        mScreens[screen]->mFog = NO_STATE;
        SetFog(0, screen);
        mScreens[screen]->mLighting = NO_STATE;
        SetLighting(0, screen);
        mScreens[screen]->mProjectionMode = NO_STATE;
        SetProjectionMode(kProjectionPerspective, screen);
        mScreens[screen]->mShading = NO_STATE;
        SetShading(kShadingGouraud, screen);
        mScreens[screen]->mShadingColorSource = NO_STATE;
        SetShadingColorSource(kShadingColorVertex, screen);
        mScreens[screen]->mSpecular = NO_STATE;
        SetSpecular(0, screen);
        mScreens[screen]->mZBuffer = NO_STATE;
        SetZBuffer(0, screen);
        mScreens[screen]->mZCompare = NO_STATE;
        SetZCompare(kCompareNever, screen);
        mDevices[screen]->mIsIn3DMode = false;
        Set3DMode(screen);
    }
    return result;
}

S32 DX7Rasterizer::ActivateTheScreen(U32 screen, GESurface *, GESurface *secondary, GETextureManager *, GEWindow *)
{
    UString cardName;
    S32 result;
    DX7Surface *surface = dynamic_cast<DX7Surface *>(secondary);
    IDirect3D7 *direct3D = NULL;
    IDirect3DDevice7 *device = NULL;
    HRESULT error = ((IDirectDraw7 *)*AT(mDevices, screen)->mScreen)->QueryInterface(IID_IDirect3D7, (void **)&direct3D);
    if (error == DD_OK)
        error = direct3D->CreateDevice(IID_IDirect3DHALDevice, *surface, &device);
    if (error == DD_OK) {
        AT(mDevices, screen)->mDirect3D = direct3D;
        AT(mDevices, screen)->mDevice = device;
        AT(mDevices, screen)->mViewport.dwX = 0;
        AT(mDevices, screen)->mViewport.dwY = 0;
        AT(mDevices, screen)->mViewport.dwWidth = surface->GetWidth();
        AT(mDevices, screen)->mViewport.dwHeight = surface->GetHeight();
        AT(mDevices, screen)->mViewport.dvMinZ = 0.0f;
        AT(mDevices, screen)->mViewport.dvMaxZ = 1.0f;
        device->SetViewport(&AT(mDevices, screen)->mViewport);
        device->SetRenderState(D3DRENDERSTATE_SPECULARENABLE, FALSE);
        device->SetRenderState(D3DRENDERSTATE_EXTENTS, FALSE);
        device->SetRenderState(D3DRENDERSTATE_CLIPPING, FALSE);
        device->SetRenderState(D3DRENDERSTATE_NORMALIZENORMALS, TRUE);
        device->SetRenderState(D3DRENDERSTATE_LOCALVIEWER, FALSE);
        device->SetRenderState(D3DRENDERSTATE_FOGVERTEXMODE, D3DFOG_LINEAR);
        device->SetRenderState(D3DRENDERSTATE_SPECULARMATERIALSOURCE, D3DMCS_MATERIAL);
        device->SetRenderState(D3DRENDERSTATE_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
        result = CreateVertexBuffers(screen);
        if (result == keseOK) {
            U32 videoMemory;
            DDDEVICEIDENTIFIER2 card;
            memset(&card, 0, sizeof(card));
            ((IDirectDraw7 *)*AT(mDevices, screen)->mScreen)->GetDeviceIdentifier(&card, 0);
            cardName = card.szDescription;
            GetTotalVideoMemory(screen, videoMemory);
            cardName.ToUpper();
            // ATI's Rage Pro with its 8 MB
            if (cardName.Find("RAGE") == cardName.GetLength() || cardName.Find("PRO") == cardName.GetLength() ||
                videoMemory > 0x800000)
                AT(mDevices, screen)->mCanModulateTextureAlpha = true;
            else
                AT(mDevices, screen)->mCanModulateTextureAlpha = false;
            // ATI's Rage 128 Pro and 3dfx's Voodoo 5
            if ((card.dwVendorId == 0x1002 && card.dwDeviceId == 0x5046) ||
                (card.dwVendorId == 0x121a && card.dwDeviceId == 9))
                AT(mDevices, screen)->mSupportsDirtyRectangles = false;
            else
                AT(mDevices, screen)->mSupportsDirtyRectangles = true;
            AT(mDevices, screen)->mStageCount = 1;
            AT(mDevices, screen)->mIsZBufferOn = TRUE;
            AT(mDevices, screen)->mIsZBufferWritten = true;
            mDevices[screen]->mIsBlending = true;
            mDevices[screen]->mBlendingSource = NO_STATE;
            mDevices[screen]->mBlendingDestination = NO_STATE;
            mDevices[screen]->mStage.mSurface = NULL;
            mDevices[screen]->mStage.mColorMode = NO_MODE;
            mDevices[screen]->mStage.mAlphaMode = NO_MODE;
            mDevices[screen]->mStage.mColorArgument1 = 0xffffffff;
            mDevices[screen]->mStage.mColorArgument2 = 0xffffffff;
            mDevices[screen]->mStage.mAlphaArgument1 = 0xffffffff;
            mDevices[screen]->mStage.mAlphaArgument2 = 0xffffffff;
            mDevices[screen]->mStage.mTextureAddressingMode = NO_FILTER;
            mDevices[screen]->mStage.mMinFilterMode = NO_FILTER;
            mDevices[screen]->mStage.mMagFilterMode = NO_FILTER;
            mDevices[screen]->mStage.mMipFilterMode = NO_FILTER;
            mDevices[screen]->mStage.mMipMapBias = FLT_MAX;
            mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        }
    } else {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

S32 DX7Rasterizer::AddLight(GELight &light, U32 screen, U32 &index)
{
    S32 result;
    for (index = 0; index < MAX_LIGHTS; index++) {
        if (sLights[index] == 0)
            break;
    }
    if (index < MAX_LIGHTS) {
        sLights[index] = 1;
        result = UpdateLight(index, light, screen);
        if (result == keseOK) {
            if (mDevices[screen]->mDevice->LightEnable(index, TRUE) != D3D_OK)
                result = kErrorNative;
        }
    } else
        result = kErrorNoMoreFiles;
    return result;
}

S32 DX7Rasterizer::AddValidScreen(GEScreen *screen)
{
    Device *device = new Device((DX7Screen *)screen);
    mDevices.push_back(device);
    return GERasterizer::AddValidScreen(screen);
}

S32 DX7Rasterizer::BeginScene(GESurface *surface, U32 screen)
{
    S32 result = keseOK;
    HRESULT error;
    SetRenderTarget(surface, screen);
    while (true) {
        error = mDevices[screen]->mDevice->BeginScene();
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(1);
    }
    if (error != D3D_OK) {
        if (error == DDERR_SURFACELOST) {
            result = kErrorFailed;
            ESRecordNativeError(error);
        } else {
            result = kErrorNative;
            ESRecordNativeError(error);
        }
    }
    return result;
}

bool DX7Rasterizer::CanDoCurrentState(GETexture *texture, U32 screen)
{
    bool canDo = false;
    DWORD passes;
    SetTexture(texture, screen);
    HRESULT error = mDevices[screen]->mDevice->ValidateDevice(&passes);
    if (error == D3D_OK)
        canDo = true;
    else
        ESRecordNativeError(error);
    return canDo;
}

S32 DX7Rasterizer::Clear(const GEColor &color, const GERectangle &rectangle, U32 screen)
{
    S32 result = keseOK;
    HRESULT error;
    D3DRECT where;
    GERectangle rounded;
    rounded = rectangle;
    rounded.RoundToNearest();
    where.lX1 = RoundDownUnsigned(rounded.GetLeft());
    where.lX2 = RoundDownUnsigned(rounded.GetRight());
    where.lY1 = RoundDownUnsigned(rounded.GetTop());
    where.lY2 = RoundDownUnsigned(rounded.GetBottom());
    while (true) {
        error = mDevices[screen]->mDevice->Clear(
            1, &where, D3DCLEAR_TARGET,
            D3DRGB(color.GetRed(), color.GetGreen(), color.GetBlue()), 0.0f, 0);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    if (error != D3D_OK) {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

S32 DX7Rasterizer::ClearZBuffer(float depth, const GERectangle &rectangle, U32 screen)
{
    S32 result = keseOK;
    HRESULT error;
    D3DRECT where;
    GERectangle rounded;
    rounded = rectangle;
    rounded.RoundToNearest();
    where.lX1 = RoundDownUnsigned(rounded.GetLeft());
    where.lX2 = RoundDownUnsigned(rounded.GetRight());
    where.lY1 = RoundDownUnsigned(rounded.GetTop());
    where.lY2 = RoundDownUnsigned(rounded.GetBottom());
    while (true) {
        error = mDevices[screen]->mDevice->Clear(1, &where, D3DCLEAR_ZBUFFER, 0, depth, 0);
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(0);
    }
    if (error != D3D_OK) {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

float DX7Rasterizer::ComputePolyAreaOfCurrentVB(U32)
{
    return 0.0f;
}

void DX7Rasterizer::ConvertToD3DMatrix(const GETransformation &transform, D3DMATRIX &matrix)
{
    matrix._11 = transform.GetElement(0, 0);
    matrix._12 = transform.GetElement(1, 0);
    matrix._13 = transform.GetElement(2, 0);
    matrix._14 = transform.GetElement(3, 0);
    matrix._21 = transform.GetElement(0, 1);
    matrix._22 = transform.GetElement(1, 1);
    matrix._23 = transform.GetElement(2, 1);
    matrix._24 = transform.GetElement(3, 1);
    matrix._31 = transform.GetElement(0, 2);
    matrix._32 = transform.GetElement(1, 2);
    matrix._33 = transform.GetElement(2, 2);
    matrix._34 = transform.GetElement(3, 2);
    matrix._41 = transform.GetElement(0, 3);
    matrix._42 = transform.GetElement(1, 3);
    matrix._43 = transform.GetElement(2, 3);
    matrix._44 = transform.GetElement(3, 3);
}

GEMovie *DX7Rasterizer::CreateMovie(const FSFileSpec &file, U32 screen)
{
    return new DX7Movie(file, screen);
}

GEMovie *DX7Rasterizer::CreateMovie(const FSFileSpec &file, U32 screen, const GERectangle &rectangle, bool isLooping)
{
    return new DX7Movie(file, screen, rectangle, isLooping);
}

GEPolygonArray *DX7Rasterizer::CreatePolygonArray(U32 size)
{
    return new DX7PolygonArray(size);
}

GEVertexArray *DX7Rasterizer::CreateVertexArray(U32 type, U32 size)
{
    GEVertexArray *vertices = NULL;
    switch (type) {
    case kVertexArrayStandard:
        vertices = new DX7StandardVertexArray(size);
        break;
    case kVertexArrayColored:
        vertices = new DX7StdColorVertexArray(size);
        break;
    }
    return vertices;
}

S32 DX7Rasterizer::CreateVertexBuffers(U32 screen)
{
    IDirect3D7 *direct3D = mDevices[screen]->mDirect3D;
    D3DVERTEXBUFFERDESC description;
    S32 result = keseOK;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwCaps = D3DVBCAPS_WRITEONLY | D3DVBCAPS_SYSTEMMEMORY;
    description.dwFVF = D3DFVF_STD_COLOR;
    description.dwNumVertices = VERTEX_BUFFER_SIZE;
    HRESULT error = direct3D->CreateVertexBuffer(&description, &mDevices[screen]->mVertexBuffer, 0);
    if (error != D3D_OK) {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

S32 DX7Rasterizer::Deactivate()
{
    U32 screen = 0;
    for (std::vector<Device *>::iterator device = mDevices.begin(); device != mDevices.end(); device++, screen++) {
        SetTexture(NULL, screen);
        if ((*device)->mVertexBuffer != NULL) {
            (*device)->mVertexBuffer->Release();
            (*device)->mVertexBuffer = NULL;
        }
        if ((*device)->mDevice != NULL) {
            RemoveAllLights(screen);
            (*device)->mDevice->Release();
            (*device)->mDevice = NULL;
        }
        if ((*device)->mDirect3D != NULL) {
            (*device)->mDirect3D->Release();
            (*device)->mDirect3D = NULL;
        }
        delete (*device)->mScreen;
        delete *device;
    }
    mDevices.clear();
    return GERasterizer::Deactivate();
}

S32 DX7Rasterizer::EndScene(U32 screen)
{
    S32 result = keseOK;
    HRESULT error;
    while (true) {
        error = mDevices[screen]->mDevice->EndScene();
        if (error != DDERR_WASSTILLDRAWING)
            break;
        Sleep(1);
    }
    if (error != D3D_OK) {
        if (error == DDERR_SURFACELOST) {
            result = kErrorFailed;
            ESRecordNativeError(error);
        } else {
            result = kErrorNative;
            ESRecordNativeError(error);
        }
    }
    return result;
}

S32 DX7Rasterizer::GetAvailableVideoMemory(U32 screen, U32 &bytes)
{
    U32 total = 0;
    U32 available = 0;
    S32 result = GetVideoMemory(screen, total, available);
    if (result == keseOK)
        bytes = available;
    return result;
}

bool DX7Rasterizer::GetCanModulateTextureAlpha(U32 screen)
{
    return mDevices[screen]->mCanModulateTextureAlpha;
}

U32 DX7Rasterizer::GetCaps(U32, U32)
{
    return 0;
}

bool DX7Rasterizer::GetDirtyRectangleSupport(U32 screen)
{
    return mDevices[screen]->mSupportsDirtyRectangles;
}

#pragma optimize("", off)

bool DX7Rasterizer::GetIsScreenValid(DX7Screen *screen)
{
    S32 returned = kErrorFailed;
    IDirect3D7 *direct3D = NULL;
    bool isFound = false;
    HRESULT theError = ((IDirectDraw7 *)*screen)->QueryInterface(IID_IDirect3D7, (void **)&direct3D);
    if (theError == DD_OK) {
        theError = direct3D->EnumDevices(FindHardwareDevice, &isFound);
        if (theError == DD_OK) {
            if (isFound)
                returned = keseOK;
        } else {
            returned = kErrorNative;
            ESRecordNativeError(theError);
        }
        direct3D->Release();
    } else {
        returned = kErrorNative;
        ESRecordNativeError(theError);
    }
    return returned == keseOK;
}

#pragma optimize("", on)

S32 DX7Rasterizer::GetTotalVideoMemory(U32 screen, U32 &bytes)
{
    U32 total = 0;
    U32 available = 0;
    S32 result = GetVideoMemory(screen, total, available);
    if (result == keseOK)
        bytes = total;
    return result;
}

S32 DX7Rasterizer::GetVideoMemory(U32 screen, U32 &total, U32 &available)
{
    S32 result = kErrorNotSupported;
    DWORD totalBytes = 0;
    DWORD availableBytes = 0;
    DDSCAPS2 caps;
    memset(&caps, 0, sizeof(caps));
    caps.dwCaps = DDSCAPS_VIDEOMEMORY;
    if (((IDirectDraw7 *)*mDevices[screen]->mScreen)->GetAvailableVidMem(&caps, &totalBytes, &availableBytes) ==
            DD_OK &&
        totalBytes > 0) {
        total = totalBytes;
        available = availableBytes;
        result = keseOK;
    }
    return result;
}

S32 DX7Rasterizer::LockVB(U32 count, U32 screen, D3DVERTEX_STD_COLOR *&vertices)
{
    HRESULT error;
    U32 flags;
    if (count <= VERTEX_BUFFER_SIZE - mDevices[screen]->mVertexCount)
        flags = DDLOCK_NOOVERWRITE | DDLOCK_WRITEONLY;
    else {
        mDevices[screen]->mVertexCount = 0;
        flags = DDLOCK_DISCARDCONTENTS | DDLOCK_WRITEONLY;
    }
    do {
        error = mDevices[screen]->mVertexBuffer->Lock(flags, (void **)&vertices, NULL);
        if (vertices == NULL || error == DDERR_SURFACEBUSY)
            Sleep(0);
    } while ((vertices == NULL && error == D3D_OK) || error == DDERR_SURFACEBUSY);
    return keseOK;
}

S32 DX7Rasterizer::RemoveAllLights(U32 screen)
{
    for (U32 i = 0; i < MAX_LIGHTS; i++)
        RemoveLight(i, screen);
    return keseOK;
}

S32 DX7Rasterizer::RemoveLight(U32 index, U32 screen)
{
    S32 result = keseOK;
    if (index < MAX_LIGHTS && sLights[index] == 1) {
        sLights[index] = 0;
        if (mDevices[screen]->mDevice->LightEnable(index, FALSE) != D3D_OK)
            result = kErrorNative;
    } else
        result = kErrorFailed;
    return result;
}

S32 DX7Rasterizer::Set2DMode(U32 screen)
{
    mDevices.size(), mDevices.size(), mDevices.size();
    GETransformation transform;
    D3DMATRIX matrix;
    if (AT(mDevices, screen)->mIsIn3DMode || AT(mDevices, screen)->mHasViewportChanged) {
        AT(mDevices, screen)->mDevice->SetRenderState(D3DRENDERSTATE_CLIPPING, TRUE);
        ConvertToD3DMatrix(transform, matrix);
        AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_WORLD, &matrix);
        AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &matrix);
        transform.SetElement(0, 0, 2.0f / AT(mDevices, screen)->mViewport.dwWidth);
        transform.SetElement(0, 3, -1.0f);
        transform.SetElement(1, 1, -2.0f / AT(mDevices, screen)->mViewport.dwHeight);
        transform.SetElement(1, 3, 1.0f);
        ConvertToD3DMatrix(transform, matrix);
        AT(mDevices, screen)->mDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &matrix);
        mDevices[screen]->mIsIn3DMode = false;
        mDevices[screen]->mHasViewportChanged = false;
    }
    return keseOK;
}

S32 DX7Rasterizer::Set3DMode(U32 screen)
{
    mDevices.size(), mDevices.size();
    GETransformation swap;                          // Direct3D's y is up
    GETransformation view(false);
    D3DMATRIX matrix;
    if (!AT(mDevices, screen)->mIsIn3DMode || AT(mDevices, screen)->mHasViewportChanged) {
        swap.SetElement(1, 1, 0.0f);
        swap.SetElement(1, 2, 1.0f);
        swap.SetElement(2, 1, 1.0f);
        swap.SetElement(2, 2, 0.0f);
        swap.Apply(mScreens[screen]->GetCameraInverse(), view);
        ConvertToD3DMatrix(view, matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_VIEW, &matrix);
        if (mScreens[screen]->mProjectionMode == kProjectionPerspective)
            ConvertToD3DMatrix(mScreens[screen]->GetPerspectiveProjection(), matrix);
        else
            ConvertToD3DMatrix(mScreens[screen]->GetOrthographicProjection(), matrix);
        mDevices[screen]->mDevice->SetTransform(D3DTRANSFORMSTATE_PROJECTION, &matrix);
        mDevices[screen]->mIsIn3DMode = true;
        mDevices[screen]->mHasViewportChanged = false;
    }
    return keseOK;
}

void DX7Rasterizer::SetAlphaTesting(U32 state, U32 screen)
{
    if (state != mScreens[screen]->mAlphaTesting) {
        if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, state) == D3D_OK)
            GERasterizer::SetAlphaTesting(state, screen);
    }
}

// Compares with the wrong state, so that this mostly does nothing for the first
// two (docs/BUGS.md)
void DX7Rasterizer::SetAlphaTestingCompareState(U32 state, U32 screen)
{
    U32 compare = 0;
    if (state == mScreens[screen]->mAlphaTesting)
        return;
    switch (state) {
    case kCompareNever:
        compare = D3DCMP_NEVER;
        break;
    case kCompareLess:
        compare = D3DCMP_LESS;
        break;
    case kCompareLessEqual:
        compare = D3DCMP_LESSEQUAL;
        break;
    case kCompareEqual:
        compare = D3DCMP_EQUAL;
        break;
    case kCompareNotEqual:
        compare = D3DCMP_NOTEQUAL;
        break;
    case kCompareGreaterEqual:
        compare = D3DCMP_GREATEREQUAL;
        break;
    case kCompareGreater:
        compare = D3DCMP_GREATER;
        break;
    case kCompareAlways:
        compare = D3DCMP_ALWAYS;
        break;
    }
    if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_ALPHAFUNC, compare) == D3D_OK)
        GERasterizer::SetAlphaTestingCompareState(state, screen);
}

void DX7Rasterizer::SetAlphaTestingRefValue(float value, U32 screen)
{
    if (value != mScreens[screen]->mAlphaTestingRefValue) {
        if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_ALPHAREF, (U32)(value * 255.0f)) == D3D_OK)
            GERasterizer::SetAlphaTestingRefValue(value, screen);
    }
}

void DX7Rasterizer::SetAmbientColor(const GEColor &color, U32 screen)
{
    mAmbientColor = color;
    mComputedAmbientColor.SetRed(color.GetRed() * mAmbientIntensity);
    mComputedAmbientColor.SetGreen(color.GetGreen() * mAmbientIntensity);
    mComputedAmbientColor.SetBlue(color.GetBlue() * mAmbientIntensity);
    S32 alpha = URound(255.0f);
    S32 red = URound(mComputedAmbientColor.GetRed() * 255.0f);
    S32 green = URound(mComputedAmbientColor.GetGreen() * 255.0f);
    S32 blue = URound(mComputedAmbientColor.GetBlue() * 255.0f);
    mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_AMBIENT, RGBA_MAKE(red, green, blue, alpha));
}

void DX7Rasterizer::SetAmbientIntensity(float intensity, U32 screen)
{
    mAmbientIntensity = intensity;
    mComputedAmbientColor.SetRed(mAmbientColor.GetRed() * intensity);
    mComputedAmbientColor.SetGreen(mAmbientColor.GetGreen() * intensity);
    mComputedAmbientColor.SetBlue(mAmbientColor.GetBlue() * intensity);
    S32 alpha = URound(255.0f);
    S32 red = URound(mComputedAmbientColor.GetRed() * 255.0f);
    S32 green = URound(mComputedAmbientColor.GetGreen() * 255.0f);
    S32 blue = URound(mComputedAmbientColor.GetBlue() * 255.0f);
    mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_AMBIENT, RGBA_MAKE(red, green, blue, alpha));
}

void DX7Rasterizer::SetAntiAliasing(U32 state, U32 screen)
{
    if (state != mScreens[screen]->mAntiAliasing) {
        U32 antiAliasing;
        if (state == 1)
            antiAliasing = D3DANTIALIAS_SORTINDEPENDENT;
        else
            antiAliasing = D3DANTIALIAS_NONE;
        if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_ANTIALIAS, antiAliasing) == D3D_OK)
            GERasterizer::SetAntiAliasing(state, screen);
    }
}

void DX7Rasterizer::SetBlending(U32 source, U32 destination, U32 screen)
{
    U32 factor = 0;
    bool isBlending;
    if (source == mScreens[screen]->mBlendingSource && destination == mScreens[screen]->mBlendingDestination)
        return;
    if (source == kBlendOne && destination == kBlendZero)
        isBlending = false;
    else
        isBlending = true;
    if (mDevices[screen]->mIsBlending != isBlending) {
        mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, isBlending);
        mDevices[screen]->mIsBlending = isBlending;
    }
    if (mDevices[screen]->mBlendingSource != source) {
        switch (source) {
        case kBlendZero:
            factor = D3DBLEND_ZERO;
            break;
        case kBlendOne:
            factor = D3DBLEND_ONE;
            break;
        case kBlendSourceColor:
            factor = D3DBLEND_SRCCOLOR;
            break;
        case kBlendInverseSourceColor:
            factor = D3DBLEND_INVSRCCOLOR;
            break;
        case kBlendSourceAlpha:
            factor = D3DBLEND_SRCALPHA;
            break;
        case kBlendInverseSourceAlpha:
            factor = D3DBLEND_INVSRCALPHA;
            break;
        case kBlendDestinationAlpha:
            factor = D3DBLEND_DESTALPHA;
            break;
        case kBlendInverseDestinationAlpha:
            factor = D3DBLEND_INVDESTALPHA;
            break;
        case kBlendDestinationColor:
            factor = D3DBLEND_DESTCOLOR;
            break;
        case kBlendInverseDestinationColor:
            factor = D3DBLEND_INVDESTCOLOR;
            break;
        case kBlendSourceAlphaSaturated:
            factor = D3DBLEND_SRCALPHASAT;
            break;
        case kBlendBothSourceAlpha:
            factor = D3DBLEND_BOTHSRCALPHA;
            break;
        case kBlendBothInverseSourceAlpha:
            factor = D3DBLEND_BOTHINVSRCALPHA;
            break;
        }
        mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND, factor);
        mDevices[screen]->mBlendingSource = source;
    }
    if (mDevices[screen]->mBlendingDestination != destination) {
        switch (destination) {
        case kBlendZero:
            factor = D3DBLEND_ZERO;
            break;
        case kBlendOne:
            factor = D3DBLEND_ONE;
            break;
        case kBlendSourceColor:
            factor = D3DBLEND_SRCCOLOR;
            break;
        case kBlendInverseSourceColor:
            factor = D3DBLEND_INVSRCCOLOR;
            break;
        case kBlendSourceAlpha:
            factor = D3DBLEND_SRCALPHA;
            break;
        case kBlendInverseSourceAlpha:
            factor = D3DBLEND_INVSRCALPHA;
            break;
        case kBlendDestinationAlpha:
            factor = D3DBLEND_DESTALPHA;
            break;
        case kBlendInverseDestinationAlpha:
            factor = D3DBLEND_INVDESTALPHA;
            break;
        case kBlendDestinationColor:
            factor = D3DBLEND_DESTCOLOR;
            break;
        case kBlendInverseDestinationColor:
            factor = D3DBLEND_INVDESTCOLOR;
            break;
        case kBlendSourceAlphaSaturated:
            factor = D3DBLEND_SRCALPHASAT;
            break;
        case kBlendBothSourceAlpha:
            factor = D3DBLEND_BOTHSRCALPHA;
            break;
        case kBlendBothInverseSourceAlpha:
            factor = D3DBLEND_BOTHINVSRCALPHA;
            break;
        }
        mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND, factor);
        mDevices[screen]->mBlendingDestination = destination;
    }
    GERasterizer::SetBlending(source, destination, screen);
}

void DX7Rasterizer::SetColorKeying(U32 state, U32 screen)
{
    if (state != mScreens[screen]->mColorKeying) {
        bool isOn;
        if (state == 1)
            isOn = true;
        else
            isOn = false;
        if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, isOn) == D3D_OK)
            GERasterizer::SetColorKeying(state, screen);
    }
}

void DX7Rasterizer::SetCulling(U32 state)
{
    if (state != mCulling) {
        U32 culling;
        switch (state) {
        case kCullClockwise:
            culling = D3DCULL_CW;
            break;
        case kCullCounterclockwise:
            culling = D3DCULL_CCW;
            break;
        default:
            culling = D3DCULL_NONE;
            break;
        }
        for (U32 i = 0; i < mDevices.size(); i++) {
            if (mDevices[i]->mDevice != NULL)
                mDevices[i]->mDevice->SetRenderState(D3DRENDERSTATE_CULLMODE, culling);
        }
        GERasterizer::SetCulling(state);
    }
}

void DX7Rasterizer::SetDebugColor(const GEColor &color)
{
    S32 alpha = URound(255.0f);
    S32 red = URound(color.GetRed() * 255.0f);
    S32 green = URound(color.GetGreen() * 255.0f);
    S32 blue = URound(color.GetBlue() * 255.0f);
    mDebugColor = RGBA_MAKE(red, green, blue, alpha);
}

void DX7Rasterizer::SetDisplayNoTextureMode(bool isOn, U32 screen)
{
    GERasterizer::SetDisplayNoTextureMode(isOn, screen);
}

void DX7Rasterizer::SetDisplayOverdrawMode(bool isOn, U32 screen)
{
    GERasterizer::SetDisplayOverdrawMode(isOn, screen);
}

void DX7Rasterizer::SetDithering(U32 state, U32 screen)
{
    if (state != mScreens[screen]->mDithering) {
        bool isOn;
        if (state == 1)
            isOn = true;
        else
            isOn = false;
        if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_DITHERENABLE, isOn) == D3D_OK)
            GERasterizer::SetDithering(state, screen);
    }
}

void DX7Rasterizer::SetDrawStyle(U32 style, U32 screen)
{
    U32 fill = 0;
    if (style == mScreens[screen]->mDrawStyle)
        return;
    switch (style) {
    case kDrawSolid:
        fill = D3DFILL_SOLID;
        break;
    case kDrawWireframe:
        fill = D3DFILL_WIREFRAME;
        break;
    case kDrawPoints:
        fill = D3DFILL_POINT;
        break;
    }
    if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_FILLMODE, fill) == D3D_OK)
        GERasterizer::SetDrawStyle(style, screen);
}

void DX7Rasterizer::SetFog(U32 state, U32 screen)
{
    if (state != mScreens[screen]->mFog) {
        bool isOn;
        if (state == 1)
            isOn = true;
        else
            isOn = false;
        if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, isOn) == D3D_OK)
            GERasterizer::SetFog(state, screen);
    }
}

void DX7Rasterizer::SetFogColor(const GEColor &color, U32 screen)
{
    if (mScreens[screen]->mFogAttributes.mColor != color) {
        if (mDevices[screen]->mDevice->SetRenderState(
                D3DRENDERSTATE_FOGCOLOR, D3DRGB(color.GetRed(), color.GetGreen(), color.GetBlue())) == D3D_OK)
            GERasterizer::SetFogColor(color, screen);
    }
}

void DX7Rasterizer::SetFogRange(float start, float end, U32 screen)
{
    if (mScreens[screen]->mFogAttributes.mStart != start)
        mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD *)&start);
    if (mScreens[screen]->mFogAttributes.mEnd != end)
        mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD *)&end);
    GERasterizer::SetFogRange(start, end, screen);
}

void DX7Rasterizer::SetFogType(U32 type, U32 screen)
{
    GERasterizer::SetFogType(type, screen);
}

void DX7Rasterizer::SetFogValue(float value, U32 screen)
{
    GERasterizer::SetFogValue(value, screen);
}

void DX7Rasterizer::SetLighting(U32 state, U32 screen)
{
    if (state != mScreens[screen]->mLighting) {
        if (state == 1)
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_LIGHTING, TRUE);
        else
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_LIGHTING, FALSE);
        GERasterizer::SetLighting(state, screen);
    }
}

void DX7Rasterizer::SetRenderTarget(GESurface *surface, U32 screen)
{
    if (surface != mScreens[screen]->mRenderTarget) {
        if (mScreens[screen]->mRenderTarget != NULL)
            mScreens[screen]->mRenderTarget->Dereference();
        mScreens[screen]->mRenderTarget = surface;
        surface->Reference();
        mDevices[screen]->mDevice->SetRenderTarget(*(DX7Surface *)surface, 0);
        mDevices[screen]->mViewport.dwWidth = surface->GetWidth();
        mDevices[screen]->mViewport.dwHeight = surface->GetHeight();
        mDevices[screen]->mDevice->SetViewport(&mDevices[screen]->mViewport);
    }
}

void DX7Rasterizer::SetShading(U32 shading, U32 screen)
{
    if (shading != mScreens[screen]->mShading) {
        U32 mode;
        if (shading == kShadingGouraud)
            mode = D3DSHADE_GOURAUD;
        else
            mode = D3DSHADE_FLAT;
        if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_SHADEMODE, mode) == D3D_OK)
            GERasterizer::SetShading(shading, screen);
    }
}

void DX7Rasterizer::SetShadingColorSource(U32 source, U32 screen)
{
    if (source != mScreens[screen]->mShadingColorSource) {
        HRESULT error;
        if (source == kShadingColorMaterial) {
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_COLORVERTEX, FALSE);
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_AMBIENTMATERIALSOURCE, D3DMCS_MATERIAL);
            error = mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);
        } else {
            D3DMATERIAL7 material;
            material.dcvAmbient.r = 1.0f;
            material.dcvAmbient.g = 1.0f;
            material.dcvAmbient.b = 1.0f;
            material.dcvAmbient.a = 1.0f;
            material.dcvDiffuse.r = 1.0f;
            material.dcvDiffuse.g = 1.0f;
            material.dcvDiffuse.b = 1.0f;
            material.dcvDiffuse.a = 1.0f;
            material.dcvEmissive.r = 0.0f;
            material.dcvEmissive.g = 0.0f;
            material.dcvEmissive.b = 0.0f;
            material.dcvEmissive.a = 0.0f;
            material.dcvSpecular.r = 0.0f;
            material.dcvSpecular.g = 0.0f;
            material.dcvSpecular.b = 0.0f;
            material.dcvSpecular.a = 0.0f;
            material.dvPower = 0.0f;
            mDevices[screen]->mDevice->SetMaterial(&material);
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_COLORVERTEX, TRUE);
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);
            error = mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
        }
        if (error == D3D_OK)
            GERasterizer::SetShadingColorSource(source, screen);
    }
}

void DX7Rasterizer::SetSpecular(U32 state, U32 screen)
{
    if (state != mScreens[screen]->mSpecular) {
        bool isOn;
        if (state == 1)
            isOn = true;
        else
            isOn = false;
        if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_SPECULARENABLE, isOn) == D3D_OK)
            GERasterizer::SetSpecular(state, screen);
    }
}

void DX7Rasterizer::SetTexture(GETexture *texture, U32 screen)
{
    U32 colorArgument1 = 0;
    U32 colorArgument2 = 0;
    U32 colorOperation = 0;
    U32 alphaArgument1 = 0;
    U32 alphaArgument2 = 0;
    U32 alphaOperation = 0;
    U32 addressing = 0;
    U32 minFilter = 0;
    U32 magFilter = 0;
    U32 mipFilter = 0;
    Screen *state = AT(mScreens, screen);
    if (texture == state->mTexture && (texture == NULL || !texture->HasChanged()))
        return;
    bool isTextured = texture != NULL;
    if (isTextured != state->mIsTextured)
        state->mIsTextured = isTextured;
    if (state->mTexture != NULL)
        state->mTexture->Dereference();
    state->mTexture = texture;
    if (texture != NULL) {
        texture->Reference();
        texture->Promote();
    }
    AT(mScreens, screen)->mTextureChangeCount++;
    if (texture != NULL) {
        Device::Stage old = AT(mDevices, screen)->mStage;
        const GETStage *stage = texture->GetStage();
        if ((IDirectDrawSurface7 *)*(DX7Surface *)stage->mTexture->GetFrameSurface() != old.mSurface) {
            AT(mDevices, screen)->mDevice->SetTexture(0, *(DX7Surface *)stage->mTexture->GetFrameSurface());
            AT(mDevices, screen)->mStage.mSurface = *(DX7Surface *)stage->mTexture->GetFrameSurface();
        }
        if (stage->mColorMode != old.mColorMode) {
            switch (stage->mColorMode) {
            case kStageDiffuse:
                colorArgument1 = D3DTA_TEXTURE;
                colorArgument2 = D3DTA_DIFFUSE;
                colorOperation = D3DTOP_SELECTARG2;
                break;
            case kStageTexture:
                colorArgument1 = D3DTA_TEXTURE;
                colorArgument2 = D3DTA_DIFFUSE;
                colorOperation = D3DTOP_SELECTARG1;
                break;
            case kStageModulate:
                colorArgument1 = D3DTA_TEXTURE;
                colorArgument2 = D3DTA_DIFFUSE;
                colorOperation = D3DTOP_MODULATE;
                break;
            case kStageModulateCurrent:
                colorArgument1 = D3DTA_TEXTURE;
                colorArgument2 = D3DTA_CURRENT;
                colorOperation = D3DTOP_MODULATE;
                break;
            }
            AT(mDevices, screen)->mDevice->SetTextureStageState(0, D3DTSS_COLOROP, colorOperation);
            AT(mDevices, screen)->mStage.mColorMode = stage->mColorMode;
            if (colorArgument1 != old.mColorArgument1) {
                mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_COLORARG1, colorArgument1);
                mDevices[screen]->mStage.mColorArgument1 = colorArgument1;
            }
            if (colorArgument2 != old.mColorArgument2) {
                mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_COLORARG2, colorArgument2);
                mDevices[screen]->mStage.mColorArgument2 = colorArgument2;
            }
        }
        if (stage->mAlphaMode != old.mAlphaMode) {
            switch (stage->mAlphaMode) {
            case kStageDiffuse:
                alphaArgument1 = D3DTA_TEXTURE;
                alphaArgument2 = D3DTA_DIFFUSE;
                alphaOperation = D3DTOP_SELECTARG2;
                break;
            case kStageTexture:
                alphaArgument1 = D3DTA_TEXTURE;
                alphaArgument2 = D3DTA_DIFFUSE;
                alphaOperation = D3DTOP_SELECTARG1;
                break;
            case kStageModulate:
                alphaArgument1 = D3DTA_TEXTURE;
                alphaArgument2 = D3DTA_DIFFUSE;
                alphaOperation = D3DTOP_MODULATE;
                break;
            case kStageModulateCurrent:
                alphaArgument1 = D3DTA_TEXTURE;
                alphaArgument2 = D3DTA_CURRENT;
                alphaOperation = D3DTOP_MODULATE;
                break;
            }
            mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, alphaOperation);
            mDevices[screen]->mStage.mAlphaMode = stage->mAlphaMode;
            if (alphaArgument1 != old.mAlphaArgument1) {
                mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_ALPHAARG1, alphaArgument1);
                mDevices[screen]->mStage.mAlphaArgument1 = alphaArgument1;
            }
            if (alphaArgument2 != old.mAlphaArgument2) {
                mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_ALPHAARG2, alphaArgument2);
                mDevices[screen]->mStage.mAlphaArgument2 = alphaArgument2;
            }
        }
        if (stage->mTextureAddressingMode != old.mTextureAddressingMode) {
            switch (stage->mTextureAddressingMode) {
            case kAddressingClamp:
                addressing = D3DTADDRESS_CLAMP;
                break;
            case kAddressingMirror:
                addressing = D3DTADDRESS_MIRROR;
                break;
            case kAddressingWrap:
                addressing = D3DTADDRESS_WRAP;
                break;
            }
            mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_ADDRESS, addressing);
            mDevices[screen]->mStage.mTextureAddressingMode = stage->mTextureAddressingMode;
        }
        if (stage->mMinFilterMode != old.mMinFilterMode) {
            switch (stage->mMinFilterMode) {
            case kFilterPoint:
                minFilter = D3DTFN_POINT;
                break;
            case kFilterLinear:
                minFilter = D3DTFN_LINEAR;
                break;
            case kFilterBest:
                minFilter = D3DTFN_ANISOTROPIC;
                break;
            }
            mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_MINFILTER, minFilter);
            mDevices[screen]->mStage.mMinFilterMode = stage->mMinFilterMode;
        }
        if (stage->mMagFilterMode != old.mMagFilterMode) {
            switch (stage->mMagFilterMode) {
            case kFilterPoint:
                magFilter = D3DTFG_POINT;
                break;
            case kFilterLinear:
                magFilter = D3DTFG_LINEAR;
                break;
            case kFilterBest:
                magFilter = D3DTFG_FLATCUBIC;
                break;
            }
            mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, magFilter);
            mDevices[screen]->mStage.mMagFilterMode = stage->mMagFilterMode;
        }
        if (stage->mMipFilterMode != old.mMipFilterMode) {
            switch (stage->mMipFilterMode) {
            case kFilterPoint:
                mipFilter = D3DTFP_NONE;
                break;
            case kFilterLinear:
                mipFilter = D3DTFP_POINT;
                break;
            case kFilterBest:
                mipFilter = D3DTFP_LINEAR;
                break;
            }
            mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, mipFilter);
            mDevices[screen]->mStage.mMipFilterMode = stage->mMipFilterMode;
        }
        if (stage->mMipMapBias != old.mMipMapBias) {
            float bias = stage->mMipMapBias;
            mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_MIPMAPLODBIAS, *(DWORD *)&bias);
            mDevices[screen]->mStage.mMipMapBias = stage->mMipMapBias;
        }
        mDevices[screen]->mDevice->SetTexture(1, NULL);
        mDevices[screen]->mDevice->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        mDevices[screen]->mDevice->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        mDevices[screen]->mStageCount = 1;
        texture->ValidateChanges();
    } else {
        mDevices[screen]->mDevice->SetTexture(0, NULL);
        mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
        mDevices[screen]->mDevice->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
        mDevices[screen]->mStageCount = 1;
        mDevices[screen]->mStage.mSurface = NULL;
        mDevices[screen]->mStage.mColorMode = NO_MODE;
        mDevices[screen]->mStage.mAlphaMode = NO_MODE;
    }
}

void DX7Rasterizer::SetViewport(const GEViewport &viewport, U32 screen)
{
    GERectangle rectangle;
    GERasterizer::SetViewport(viewport, screen);
    rectangle = viewport.GetViewRectangle();
    rectangle.RoundToNearest();
    mDevices[screen]->mViewport.dwX = RoundDownUnsigned(rectangle.GetLeft());
    AT(mDevices, screen)->mViewport.dwY = RoundDownUnsigned(rectangle.GetTop());
    AT(mDevices, screen)->mViewport.dwWidth = RoundDownUnsigned(rectangle.GetWidth());
    AT(mDevices, screen)->mViewport.dwHeight = RoundDownUnsigned(rectangle.GetHeight());
    viewport.GetDepthRange(AT(mDevices, screen)->mViewport.dvMinZ, AT(mDevices, screen)->mViewport.dvMaxZ);
    AT(mDevices, screen)->mDevice->SetViewport(&AT(mDevices, screen)->mViewport);
    AT(mDevices, screen)->mHasViewportChanged = true;
}

void DX7Rasterizer::SetWaitForVSync(bool waitForVSync, U32 screen)
{
    GERasterizer::SetWaitForVSync(waitForVSync, screen);
}

void DX7Rasterizer::SetZBuffer(U32 state, U32 screen)
{
    bool isWritten = (state & kZBufferWrite) > 0;
    U32 isOn = TRUE;
    if (state != mScreens[screen]->mZBuffer) {
        if (!((state & kZBufferTest) > 0) && !isWritten)
            isOn = FALSE;
        if (mDevices[screen]->mIsZBufferOn != isOn) {
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, isOn);
            mDevices[screen]->mIsZBufferOn = isOn;
        }
        if (mDevices[screen]->mIsZBufferWritten != isWritten) {
            mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, isWritten);
            mDevices[screen]->mIsZBufferWritten = isWritten;
        }
        GERasterizer::SetZBuffer(state, screen);
    }
}

void DX7Rasterizer::SetZCompare(U32 state, U32 screen)
{
    U32 compare = 0;
    if (state == mScreens[screen]->mZCompare)
        return;
    switch (state) {
    case kCompareNever:
        compare = D3DCMP_NEVER;
        break;
    case kCompareLess:
        compare = D3DCMP_LESS;
        break;
    case kCompareLessEqual:
        compare = D3DCMP_LESSEQUAL;
        break;
    case kCompareEqual:
        compare = D3DCMP_EQUAL;
        break;
    case kCompareNotEqual:
        compare = D3DCMP_NOTEQUAL;
        break;
    case kCompareGreaterEqual:
        compare = D3DCMP_GREATEREQUAL;
        break;
    case kCompareGreater:
        compare = D3DCMP_GREATER;
        break;
    case kCompareAlways:
        compare = D3DCMP_ALWAYS;
        break;
    }
    if (mDevices[screen]->mDevice->SetRenderState(D3DRENDERSTATE_ZFUNC, compare) == D3D_OK)
        GERasterizer::SetZCompare(state, screen);
}

S32 DX7Rasterizer::ShowScene(U32 screen)
{
    S32 result;
    GE2DPoint origin;
    Screen *state = mScreens[screen];
    state->mFrameCount++;
    if (state->mFrameCount == STATISTICS_FRAMES) {
        state->mDrawnPolyAreaPerFrame = state->mDrawnPolyArea * (1.0f / STATISTICS_FRAMES);
        state->mDrawnPolysPerFrame = state->mDrawnPolyCount * (1.0f / STATISTICS_FRAMES);
        state->mScenePolysPerFrame = state->mScenePolyCount * (1.0f / STATISTICS_FRAMES);
        state->mTextureChangesPerFrame = state->mTextureChangeCount * (1.0f / STATISTICS_FRAMES);
        U32 now = TMGetTime();
        float elapsed = (float)(now - state->mTime);
        if (elapsed > 0.0f) {
            state->mDrawnPolyAreaPerSecond = state->mDrawnPolyArea * 1000.0f / elapsed;
            state->mDrawnPolysPerSecond = state->mDrawnPolyCount * 1000.0f / elapsed;
            state->mFramesPerSecond = state->mFrameCount * 1000.0f / elapsed;
            state->mScenePolysPerSecond = state->mScenePolyCount * 1000.0f / elapsed;
        } else {
            state->mDrawnPolyAreaPerSecond = 0.0f;
            state->mDrawnPolysPerSecond = 0.0f;
            state->mFramesPerSecond = 0.0f;
            state->mScenePolysPerSecond = 0.0f;
        }
        state->mTime = now;
        state->mDrawnPolyArea = 0.0f;
        state->mDrawnPolyCount = 0;
        state->mFrameCount = 0;
        state->mScenePolyCount = 0;
        state->mTextureChangeCount = 0;
    }
    if (state->mScreen->GetIsFullScreen())
        result = state->mPrimarySurface->Flip(state->mWaitForVSync);
    else {
        HRESULT error;
        IDirectDrawSurface7 *primary = *(DX7Surface *)state->mPrimarySurface;
        IDirectDrawSurface7 *secondary = *(DX7Surface *)state->mSecondarySurface;
        RECT from;
        RECT to;
        from.left = 0;
        from.top = 0;
        from.right = state->mSecondarySurface->GetWidth();
        from.bottom = state->mSecondarySurface->GetHeight();
        origin = state->mWindow->GetClientOrigin();
        to.left = URound(origin.GetX());
        to.top = URound(origin.GetY());
        to.right = to.left + from.right;
        to.bottom = to.top + from.bottom;
        while (true) {
            error = primary->Blt(&to, secondary, &from, 0, NULL);
            if (error != DDERR_WASSTILLDRAWING)
                break;
            Sleep(0);
        }
        if (error == DD_OK)
            result = keseOK;
        else {
            ESRecordNativeError(error);
            result = kErrorNative;
        }
    }
    return result;
}

S32 DX7Rasterizer::UnlockVB(U32 screen)
{
    S32 result;
    HRESULT error;
    while (true) {
        error = mDevices[screen]->mVertexBuffer->Unlock();
        if (error != DDERR_SURFACEBUSY)
            break;
        Sleep(0);
    }
    if (error == D3D_OK)
        result = keseOK;
    else {
        result = kErrorNative;
        ESRecordNativeError(error);
    }
    return result;
}

S32 DX7Rasterizer::UpdateLight(U32 index, GELight &light, U32 screen)
{
    S32 result = keseOK;
    if (index < MAX_LIGHTS && sLights[index] == 1) {
        D3DLIGHT7 wanted;
        memset(&wanted, 0, sizeof(wanted));
        wanted.dltType = light.GetStyle() == 0 ? D3DLIGHT_POINT : D3DLIGHT_DIRECTIONAL;
        wanted.dvPosition.x = light.GetLocation().GetX();
        wanted.dvPosition.y = light.GetLocation().GetY();
        wanted.dvPosition.z = light.GetLocation().GetZ();
        wanted.dvDirection.x = -light.GetDirection().GetX();
        wanted.dvDirection.y = -light.GetDirection().GetY();
        wanted.dvDirection.z = -light.GetDirection().GetZ();
        wanted.dcvDiffuse.r = light.GetComputedColor().GetRed();
        wanted.dcvDiffuse.g = light.GetComputedColor().GetGreen();
        wanted.dcvDiffuse.b = light.GetComputedColor().GetBlue();
        wanted.dvAttenuation0 = light.GetAttenuation0();
        wanted.dvAttenuation1 = light.GetAttenuation1();
        wanted.dvAttenuation2 = light.GetAttenuation2();
        wanted.dvRange = light.GetRange();
        if (mDevices[screen]->mDevice->SetLight(index, &wanted) != D3D_OK)
            result = kErrorNative;
    } else
        result = kErrorFailed;
    return result;
}
