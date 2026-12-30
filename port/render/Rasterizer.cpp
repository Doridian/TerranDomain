#include "Rasterizer.h"

#include "Arrays.h"
#include "Screen.h"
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

RenderRasterizer::RenderRasterizer(const UString &name) : GERasterizer(name)
{
    for (U32 i = 0; i < kMaxLights; i++)
        mIsLightUsed[i] = false;
}

RenderRasterizer::~RenderRasterizer() {}

S32 RenderRasterizer::ActivateRasterizer()
{
    if (mScreens.empty())
        AddValidScreen(new RenderScreen);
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
    for (index = 0; index < kMaxLights; index++) {
        if (!mIsLightUsed[index]) {
            mIsLightUsed[index] = true;
            return UpdateLight(index, light, screen);
        }
    }
    return kErrorNoMoreFiles;
}

S32 RenderRasterizer::RemoveLight(U32 index, U32)
{
    if (index >= kMaxLights || !mIsLightUsed[index])
        return kErrorFailed;
    mIsLightUsed[index] = false;
    return keseOK;
}

S32 RenderRasterizer::RemoveAllLights(U32 screen)
{
    for (U32 i = 0; i < kMaxLights; i++)
        RemoveLight(i, screen);
    return keseOK;
}

S32 RenderRasterizer::UpdateLight(U32 index, GELight &light, U32)
{
    if (index >= kMaxLights || !mIsLightUsed[index])
        return kErrorFailed;
    mLights[index] = light;
    return keseOK;
}

S32 RenderRasterizer::BeginScene(GESurface *surface, U32 screen)
{
    SetRenderTarget(surface, screen);
    return keseOK;
}

bool RenderRasterizer::CanDoCurrentState(GETexture *texture, U32 screen)
{
    SetTexture(texture, screen);
    return true;
}

GEMovie *RenderRasterizer::CreateMovie(const FSFileSpec &file, U32) { return new NoMovie(file, false); }

GEMovie *RenderRasterizer::CreateMovie(const FSFileSpec &file, U32, const GERectangle &, bool isLooping)
{
    return new NoMovie(file, isLooping);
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
}

void RenderRasterizer::SetTexture(GETexture *texture, U32 screen)
{
    Screen *state = mScreens[screen];
    if (texture == state->mTexture)
        return;
    if (texture != NULL)
        texture->Reference();
    if (state->mTexture != NULL)
        state->mTexture->Dereference();
    state->mTexture = texture;
    state->mIsTextured = texture != NULL;
    state->mTextureChangeCount++;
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
        state->mTextureChangeCount = 0;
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
