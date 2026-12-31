#include "Rasterizer.h"

#include "../../src/common/Look.h"

#include "Arrays.h"
#include "Screen.h"
#include "Movie.h"
#include "Surface.h"

#include "../platform/Modules.h"

#include "../../src/lle/ErrorSystem.h"
#include "../../src/lle/GEMovie.h"
#include "../../src/lle/GETextureManager.h"
#include "../../src/lle/GEWindow.h"
#include "../../src/lle/PIMModule.h"
#include "../../src/lle/TMTimer.h"

static const U32 kNoState = 0xffffffff;             // so that the first call sets it
static const U32 kVideoMemory = 256 << 20;          // more than the game's settings ask for anywhere

// A film that is over before it starts.
class NoMovie : public GEMovie {
public:
    NoMovie(const FSFileSpec &file, bool isLooping)
        : mFilename(file.GetVolume() + file.GetDirectory() + file.GetFile()), mIsLooping(isLooping) {}

    virtual UString GetFilename() const { return mFilename; }
    virtual bool GetIsLooping() const { return mIsLooping; }
    virtual bool GetIsPlaying() const { return false; }
    virtual bool GetIsReady() const { return false; }
    virtual bool GetJustStarted() const { return false; }
    virtual S32 RenderFrame() { return kErrorNoMoreFiles; }
    virtual void Stop() {}

private:
    UString mFilename;
    bool mIsLooping;
};

RenderDevice *gRenderDevice;

RenderRasterizer::RenderRasterizer(const UString &name) : GERasterizer(name), mState()
{
    mState.mDepths[1] = 1.0f;
    mState.mMaterial[0] = mState.mMaterial[1] = mState.mMaterial[2] = mState.mMaterial[3] = 1.0f;
    mIsIn3DMode = false;
    mHasViewportChanged = true;
    mWaterPhase = 0.0f;
}

RenderRasterizer::~RenderRasterizer() {}

S32 RenderRasterizer::ActivateRasterizer()
{
    if (mScreens.empty())
    {
        static RenderScreen *sScreen;
        sScreen = new RenderScreen;
        AddValidScreen(sScreen);
        gLook.mAddMode = [](U32 width, U32 height) { sScreen->SetOwnSize(width, height); };
    }
    OfferShadows();
    static RenderState *sState;
    sState = &mState;
    gLook.mSetSky = [](const float *lightDirection, const float *lightColor, const float *horizon, const float *top) {
        for (U32 i = 0; i < 3; i++) {
            sState->mToSun[i] = -lightDirection[i];
            sState->mSunColor[i] = lightColor[i];
            sState->mSkyColors[0][i] = horizon[i];
            sState->mSkyColors[1][i] = top[i];
        }
    };
    return keseOK;
}

S32 RenderRasterizer::Deactivate()
{
    for (U32 i = 0; i < mScreens.size(); i++) {
        SetTexture(NULL, i);
        delete (RenderScreen *)mScreens[i]->mScreen;
    }
    RemoveAllLights(0);
    return GERasterizer::Deactivate();
}

// What both ways to activate end with: every state as the original's renderer sets it.
void RenderRasterizer::Use(U32 screen, GETextureManager *manager, GEWindow *window, GESurface *primary, GESurface *secondary)
{
    Screen *state = mScreens[screen];
    state->mScreen->SetTextureManager(manager);
    manager->SetScreen(state->mScreen);
    state->mPrimarySurface = primary;
    state->mSecondarySurface = secondary;
    state->mTexture = NULL;
    state->mRenderTarget = NULL;
    state->mWindow = window;
    state->mIsActivated = true;
    SetRenderTarget(secondary, screen);
    secondary->Reference();
}

S32 RenderRasterizer::ActivateRenderingSurface(U32 screen, GETextureManager *manager, GEWindow *window, U32 width, U32 height)
{
    GEScreen *theScreen = mScreens[screen]->mScreen;
    const GEVideoMode &mode = theScreen->GetCurrentMode();
    GESurfaceDescription description;
    GESurface *surface;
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
    S32 result = theScreen->CreateSurface(description, &surface);
    if (result == keseOK)
        Use(screen, manager, window, surface, surface);
    return result;
}

S32 RenderRasterizer::ActivateScreen(U32 screen, GETextureManager *manager, GEWindow *window, U32 backBufferCount,
                                     bool hasZBuffer, U32 zBufferFormat)
{
    GEScreen *theScreen = mScreens[screen]->mScreen;
    const GEVideoMode &mode = theScreen->GetCurrentMode();
    bool isFullScreen = theScreen->GetIsFullScreen();
    GESurfaceDescription description;
    GESurface *primary = NULL;
    GESurface *secondary = NULL;
    description.mType = isFullScreen && backBufferCount > 0 ? kSurfacePrimaryFlipping : kSurfacePrimary;
    description.mWidth = mode.mWidth;
    description.mHeight = mode.mHeight;
    description.mPixelFormat = mode.mPixelFormat;
    description.mPixelDepth = mode.mPixelDepth;
    description.mVolatility = 0;
    description.mBackBufferCount = isFullScreen ? backBufferCount : 0;
    description.mMipLevelCount = 0;
    description.mIs3DRenderable = true;
    description.mIsTransparencyEnabled = false;
    S32 result = theScreen->CreateSurface(description, &primary);
    if (result != keseOK)
        return result;
    if (isFullScreen && backBufferCount > 0)
        secondary = primary->GetAttachedSurface(0);
    else if (!isFullScreen && backBufferCount == 1) {
        description.mType = kSurfaceOffscreen;
        description.mWidth = window->GetWidth();
        description.mHeight = window->GetHeight();
        result = theScreen->CreateSurface(description, &secondary);
        if (result != keseOK) {
            primary->Dereference();
            return result;
        }
    } else
        secondary = primary;        // the original has none then, and crashes
    if (hasZBuffer) {
        GESurface *zBuffer;
        description.mType = kSurfaceDepth;
        description.mWidth = secondary->GetWidth();
        description.mHeight = secondary->GetHeight();
        description.mPixelFormat = zBufferFormat;
        description.mBackBufferCount = 0;
        if (theScreen->CreateSurface(description, &zBuffer) == keseOK) {
            secondary->AttachSurface(zBuffer);
            zBuffer->Dereference();
        }
    }
    Use(screen, manager, window, primary, secondary);
    if (!isFullScreen && secondary != primary)
        secondary->Dereference();
    Screen *state = mScreens[screen];
    state->mAlphaTesting = kNoState;
    SetAlphaTesting(0, screen);
    state->mAlphaTestingCompareState = kNoState;
    SetAlphaTestingCompareState(kCompareNever, screen);
    SetAlphaTestingRefValue(0.0f, screen);
    state->mAntiAliasing = kNoState;
    SetAntiAliasing(0, screen);
    SetBlending(kBlendOne, kBlendZero, screen);
    state->mColorKeying = kNoState;
    SetColorKeying(0, screen);
    mCulling = kNoState;
    SetCulling(kCullNone);
    state->mDithering = kNoState;
    SetDithering(0, screen);
    state->mDrawStyle = kNoState;
    SetDrawStyle(kDrawSolid, screen);
    state->mFog = kNoState;
    SetFog(0, screen);
    state->mLighting = kNoState;
    SetLighting(0, screen);
    state->mProjectionMode = kNoState;
    SetProjectionMode(kProjectionPerspective, screen);
    state->mShading = kNoState;
    SetShading(kShadingGouraud, screen);
    state->mShadingColorSource = kNoState;
    SetShadingColorSource(kShadingColorVertex, screen);
    state->mSpecular = kNoState;
    SetSpecular(0, screen);
    state->mZBuffer = kNoState;
    SetZBuffer(0, screen);
    state->mZCompare = kNoState;
    SetZCompare(kCompareNever, screen);
    return keseOK;
}

S32 RenderRasterizer::AddLight(GELight &light, U32 screen, U32 &index)
{
    for (index = 0; index < kRenderLights; index++) {
        if (!mState.mLights[index].mIsOn) {
            mState.mLights[index].mIsOn = true;
            return UpdateLight(index, light, screen);
        }
    }
    return kErrorNoMoreFiles;
}

S32 RenderRasterizer::RemoveLight(U32 index, U32)
{
    if (index >= kRenderLights || !mState.mLights[index].mIsOn)
        return kErrorFailed;
    mState.mLights[index].mIsOn = false;
    return keseOK;
}

S32 RenderRasterizer::RemoveAllLights(U32 screen)
{
    for (U32 i = 0; i < kRenderLights; i++)
        RemoveLight(i, screen);
    return keseOK;
}

S32 RenderRasterizer::UpdateLight(U32 index, GELight &light, U32)
{
    if (index >= kRenderLights || !mState.mLights[index].mIsOn)
        return kErrorFailed;
    RenderLight &wanted = mState.mLights[index];
    wanted.mIsDirectional = light.GetStyle() != 0;
    wanted.mPosition[0] = light.GetLocation().GetX();
    wanted.mPosition[1] = light.GetLocation().GetY();
    wanted.mPosition[2] = light.GetLocation().GetZ();
    wanted.mToLight[0] = light.GetDirection().GetX();
    wanted.mToLight[1] = light.GetDirection().GetY();
    wanted.mToLight[2] = light.GetDirection().GetZ();
    wanted.mColor[0] = light.GetComputedColor().GetRed();
    wanted.mColor[1] = light.GetComputedColor().GetGreen();
    wanted.mColor[2] = light.GetComputedColor().GetBlue();
    wanted.mAttenuation[0] = light.GetAttenuation0();
    wanted.mAttenuation[1] = light.GetAttenuation1();
    wanted.mAttenuation[2] = light.GetAttenuation2();
    wanted.mRange = light.GetRange();
    return keseOK;
}

S32 RenderRasterizer::BeginScene(GESurface *surface, U32 screen)
{
    SetRenderTarget(surface, screen);
    if (gRenderDevice != NULL)
        gRenderDevice->Enter();
    return keseOK;
}

S32 RenderRasterizer::EndScene(U32)
{
    if (gRenderDevice != NULL)
        gRenderDevice->Leave();
    return keseOK;
}

bool RenderRasterizer::CanDoCurrentState(GETexture *texture, U32 screen)
{
    SetTexture(texture, screen);
    return true;
}

static GEMovie *Play(const FSFileSpec &file, U32 screen, bool isLooping)
{
    GEMovie *movie = gRenderDevice != NULL ? RenderMovie::Open(file, screen, isLooping) : NULL;
    return movie != NULL ? movie : new NoMovie(file, isLooping);
}

GEMovie *RenderRasterizer::CreateMovie(const FSFileSpec &file, U32 screen) { return Play(file, screen, false); }

GEMovie *RenderRasterizer::CreateMovie(const FSFileSpec &file, U32 screen, const GERectangle &, bool isLooping)
{
    return Play(file, screen, isLooping);
}

GEPolygonArray *RenderRasterizer::CreatePolygonArray(U32 size) { return new RenderPolygons(size); }

GEVertexArray *RenderRasterizer::CreateVertexArray(U32 type, U32 size)
{
    return type == kVertexArrayStandard || type == kVertexArrayColored ? new RenderVertices(type, size) : NULL;
}

S32 RenderRasterizer::GetAvailableVideoMemory(U32, U32 &bytes)
{
    bytes = kVideoMemory;
    return keseOK;
}

S32 RenderRasterizer::GetTotalVideoMemory(U32, U32 &bytes)
{
    bytes = kVideoMemory;
    return keseOK;
}

void RenderRasterizer::SetRenderTarget(GESurface *surface, U32 screen)
{
    Screen *state = mScreens[screen];
    if (surface == state->mRenderTarget)
        return;
    surface->Reference();
    if (state->mRenderTarget != NULL)
        state->mRenderTarget->Dereference();
    state->mRenderTarget = surface;
    mState.mTarget = (RenderSurface *)surface;
    mState.mViewport[2] = surface->GetWidth();
    mState.mViewport[3] = surface->GetHeight();
}

void RenderRasterizer::SetTexture(GETexture *texture, U32 screen)
{
    Screen *state = mScreens[screen];
    if (texture == state->mTexture && (texture == NULL || gRenderDevice == NULL || !texture->HasChanged()))
        return;
    if (texture != NULL)
        texture->Reference();
    if (state->mTexture != NULL)
        state->mTexture->Dereference();
    state->mTexture = texture;
    state->mIsTextured = texture != NULL;
    state->mTextureChangeCount++;
    if (gRenderDevice == NULL)
        return;
    mState.mTexture = NULL;
    if (texture == NULL)
        return;
    texture->Promote();
    const GETStage *stage = texture->GetStage();
    mState.mTexture = (RenderSurface *)stage->mTexture->GetFrameSurface();
    mState.mColorMode = stage->mColorMode;
    mState.mAlphaMode = stage->mAlphaMode;
    mState.mAddressing = stage->mTextureAddressingMode;
    mState.mMinFilter = stage->mMinFilterMode;
    mState.mMagFilter = stage->mMagFilterMode;
    mState.mMipFilter = stage->mMipFilterMode;
    mState.mMipBias = stage->mMipMapBias;
    texture->ValidateChanges();
}

// The frames are counted: the game asks how many there are in a second.
S32 RenderRasterizer::ShowScene(U32 screen)
{
    static const U32 kFrames = 12;
    Screen *state = mScreens[screen];
    if (++state->mFrameCount == kFrames) {
        U32 now = TMGetTime();
        U32 elapsed = now - state->mTime;
        state->mFramesPerSecond = elapsed > 0 ? kFrames * 1000.0f / elapsed : 0.0f;
        state->mTextureChangesPerFrame = state->mTextureChangeCount * (1.0f / kFrames);
        state->mTime = now;
        state->mFrameCount = 0;
        state->mScenePolysPerFrame = state->mScenePolyCount * (1.0f / kFrames);
        state->mScenePolyCount = 0;
        state->mTextureChangeCount = 0;
    }
    if (gRenderDevice != NULL) {
        gRenderDevice->Enter();
        // what was drawn is on the first surface then, where the pointer's thread draws on; in a window it's copied there
        RenderSurface *primary = (RenderSurface *)state->mPrimarySurface;
        if (primary->Flip(state->mWaitForVSync) != keseOK)
            primary = (RenderSurface *)state->mSecondarySurface;
        gRenderDevice->Show(primary, state->mWaitForVSync);
        gRenderDevice->Leave();
    }
    return keseOK;
}

// --- as a plug-in

static UString &Name()
{
    static UString sName("Direct3D");       // the original's: the game's settings keep it
    return sName;
}

static RenderRasterizer *TheRasterizer()
{
    static RenderRasterizer *sRasterizer = new RenderRasterizer(Name());
    return sRasterizer;
}

static const UString &GetPluginName() { return Name(); }
static U32 GetPluginType() { return kPluginRasterizer; }
static bool IsPluginValid() { return true; }
static GERasterizer *GetRasterizer() { return TheRasterizer(); }

static FARPROC Find(const char *name)
{
    if (strcmp(name, "PIMGetName") == 0)
        return (FARPROC)GetPluginName;
    if (strcmp(name, "PIMGetType") == 0)
        return (FARPROC)GetPluginType;
    if (strcmp(name, "PIMIsValid") == 0)
        return (FARPROC)IsPluginValid;
    if (strcmp(name, "RPIMGetRasterizer") == 0)
        return (FARPROC)GetRasterizer;
    return NULL;
}

void RenderRegister() { PlatformAddPlugin("DX7HRDisplay.dll", Find); }
