// GERasterizer: the interface to the renderer (lle's exports). A plug-in of the
// kind 'rast' implements it: dx7 and dx7tnl are the game's. docs/ENGINE.md,
// "The renderer's interface", says what each function has to do.
//
// The states are kept here, one set for each screen. A renderer's Set...
// changes its device if the value is another one, then calls the function here.
#ifndef LLE_GERASTERIZER_H
#define LLE_GERASTERIZER_H

#include "GEViewport.h"
#include "GEGridLine.h"
#include "GEPolygonArray.h"
#include "GEScreen.h"
#include "GESurface.h"
#include "GEText.h"
#include "GETexture.h"
#include "GEVertexArray.h"
#include "GEWindow.h"
#include "TSLocks.h"
#include "U2DPoint.h"

#include <vector>

class GEBitmap;
class GELight;
class GELine;
class GEModel;
class GEMovie;
class GEPhysicalModel;
class GEPoint;
class GERhombus;
class GETerrainMesh;
class GETextureManager;
template <class T> class U2DRectangle;

// The values of the states; what they do is what dx7 does with them, their
// names are ours.
enum {
    kCompareNever = 0,
    kCompareLess = 1,
    kCompareLessEqual = 2,
    kCompareEqual = 3,
    kCompareNotEqual = 4,
    kCompareGreaterEqual = 5,
    kCompareGreater = 6,
    kCompareAlways = 7
};
enum {
    kBlendZero = 0,
    kBlendOne = 1,
    kBlendSourceColor = 2,
    kBlendInverseSourceColor = 3,
    kBlendSourceAlpha = 4,
    kBlendInverseSourceAlpha = 5,
    kBlendDestinationAlpha = 6,
    kBlendInverseDestinationAlpha = 7,
    kBlendDestinationColor = 8,
    kBlendInverseDestinationColor = 9,
    kBlendSourceAlphaSaturated = 10,
    kBlendBothSourceAlpha = 11,
    kBlendBothInverseSourceAlpha = 12
};
enum {
    kCullNone = 0,
    kCullClockwise = 1,
    kCullCounterclockwise = 2
};
enum {
    kDrawSolid = 0,
    kDrawWireframe = 1,
    kDrawPoints = 2
};
enum {
    kProjectionOrthographic = 0,
    kProjectionPerspective = 1
};
enum {
    kShadingFlat = 0,
    kShadingGouraud = 1
};
enum {
    kShadingColorMaterial = 0,
    kShadingColorVertex = 1
};
enum {                              // both or neither, too
    kZBufferWrite = 1,
    kZBufferTest = 2
};

struct GERFogAttributes {
    GERFogAttributes() : mColor(1.0f, 1.0f, 1.0f)
    {
        mType = 0;
        mValue = 1.0f;
        mStart = 0.0f;
        mEnd = 1.0f;
        mInverseRange = 1.0f;
    }

    GEColor mColor;
    U32 mType;
    float mValue;
    float mStart;
    float mEnd;
    float mInverseRange;            // one by the way from start to end
};

ASSERT_SIZE(GERFogAttributes, 0x20);

class LLE_API GERasterizer {
protected:
    // What a screen has. The name is ours
    struct Screen : public GEViewport {
        Screen(GEScreen *screen);
        ~Screen();

        GERFogAttributes mFogAttributes;
        GEScreen *mScreen;
        GESurface *mPrimarySurface;
        GESurface *mSecondarySurface;
        GESurface *mRenderTarget;
        GETexture *mTexture;
        GEWindow *mWindow;
        float mAlphaTestingRefValue;
        float mDrawnPolyArea;
        float mDrawnPolyAreaPerFrame;
        float mDrawnPolyAreaPerSecond;
        float mDrawnPolysPerFrame;
        float mDrawnPolysPerSecond;
        float mFramesPerSecond;
        float mScenePolysPerFrame;
        float mScenePolysPerSecond;
        float mTextureChangesPerFrame;
        U32 mAlphaTesting;
        U32 mAlphaTestingCompareState;
        U32 mAntiAliasing;
        U32 mBlendingSource;
        U32 mBlendingDestination;
        U32 mColorKeying;
        U32 mDithering;
        U32 mDrawStyle;
        U32 mFog;
        U32 mLighting;
        U32 mProjectionMode;
        U32 mShading;
        U32 mShadingColorSource;
        U32 mSpecular;
        U32 mZBuffer;
        U32 mZCompare;
        U32 mDrawnPolyCount;
        U32 mFrameCount;
        U32 mScenePolyCount;
        U32 mTime;                  // when the statistics started
        U32 mTextureChangeCount;
        bool mIsTextured;
        bool mIsActivated;
        bool mWaitForVSync;
    };

    ASSERT_SIZE(Screen, 0x340);

public:
    // The errors are ErrorSystem.h's; keseOK is 0.
    virtual S32 ActivateScreen(U32 screen, GETextureManager *manager, GEWindow *window, U32 backBufferCount,
                               bool hasZBuffer, U32 zBufferFormat) = 0;
    virtual S32 ActivateRenderingSurface(U32 screen, GETextureManager *manager, GEWindow *window, U32 width,
                                         U32 height) = 0;
    virtual S32 AddLight(GELight &light, U32 screen, U32 &index) = 0;
    virtual S32 AddValidScreen(GEScreen *screen);
    virtual S32 BeginScene(GESurface *surface, U32 screen) = 0;
    virtual bool CanDoCurrentState(GETexture *texture, U32 screen) = 0;
    virtual S32 Clear(const GEColor &color, const GERectangle &rectangle, U32 screen) = 0;
    virtual S32 ClearZBuffer(float depth, const GERectangle &rectangle, U32 screen) = 0;
    // VC6 lays overloads out last to first
    virtual GEMovie *CreateMovie(const FSFileSpec &file, U32 screen) = 0;
    virtual GEMovie *CreateMovie(const FSFileSpec &file, U32 screen, const GERectangle &rectangle, bool) = 0;
    virtual GEPolygonArray *CreatePolygonArray(U32 size) = 0;
    virtual GEVertexArray *CreateVertexArray(U32 type, U32 size) = 0;
    virtual S32 Deactivate();
    virtual S32 Draw(GEBitmap *bitmap, U32 screen) = 0;
    virtual S32 Draw(GELine *lines, U32 count, U32 screen) = 0;
    virtual S32 Draw(GEModel *model, U32 screen, float lodScale, bool orthographic) = 0;
    virtual S32 Draw(GEPoint *points, U32 count, U32 screen) = 0;
    virtual S32 Draw(GERhombus *rhombus, U32 screen) = 0;
    virtual S32 Draw(GEText *text, GESurface *surface) = 0;
    virtual S32 Draw(GEText *text, const GERectangle &clip, GESurface *surface) = 0;
    virtual S32 Draw(GETerrainMesh &mesh, U32 screen, bool orthographic) = 0;
    virtual S32 Draw(GEPolygonArray &polygons, U32 polygonCount, GEVertexArray &vertices, U32 vertexCount,
                     GETexture *texture, U32 screen, bool) = 0;
    virtual S32 Draw3DLine(std::vector<std::pair<GE3DPoint, float> > &points, GETexture *texture, float, U32 screen,
                           bool) = 0;
    virtual S32 DrawGridLines(GETerrainMesh &mesh, std::vector<GEGridLine<S32> > &lines,
                              GETexture *texture, float, U32 screen, bool) = 0;
    virtual S32 DrawSky(GEModel *sky, U32 screen, float lodScale, bool orthographic) = 0;
    virtual S32 DrawTerrainGrid(GETerrainMesh &mesh, U32 screen, bool) = 0;
    virtual S32 DrawTerrainHighlight(GETerrainMesh &mesh, const U2DRectangle<S32> &area, U32 screen, bool,
                                     const GEColor &color, float opacity) = 0;
    virtual S32 DrawWater(GETerrainMesh &mesh, U32 screen, bool) = 0;
    virtual S32 EndScene(U32 screen) = 0;
    virtual S32 GetAvailableVideoMemory(U32 screen, U32 &bytes) = 0;
    virtual S32 GetTotalVideoMemory(U32 screen, U32 &bytes) = 0;
    virtual U32 GetCaps(U32, U32) = 0;
    virtual bool GetCanModulateTextureAlpha(U32 screen) = 0;
    virtual bool GetDirtyRectangleSupport(U32 screen) = 0;
    virtual void Light(GETerrainMesh &mesh, U32 screen) = 0;
    virtual S32 RemoveAllLights(U32 screen) = 0;
    virtual S32 RemoveLight(U32 index, U32 screen) = 0;
    virtual void SetAlphaTesting(U32 state, U32 screen);
    virtual void SetAlphaTestingCompareState(U32 state, U32 screen);
    virtual void SetAlphaTestingRefValue(float value, U32 screen);
    virtual void SetAmbientColor(const GEColor &color, U32 screen);     // of all screens
    virtual void SetAmbientIntensity(float intensity, U32 screen);      // of all screens
    virtual void SetAntiAliasing(U32 state, U32 screen);
    virtual void SetBlending(U32 source, U32 destination, U32 screen);
    virtual void SetColorKeying(U32 state, U32 screen);
    virtual void SetCulling(U32 state);
    virtual void SetDebugColor(const GEColor &color) = 0;
    virtual void SetDisplayNoTextureMode(bool isOn, U32 screen);        // do nothing
    virtual void SetDisplayOverdrawMode(bool isOn, U32 screen);
    virtual void SetDithering(U32 state, U32 screen);
    virtual void SetDrawStyle(U32 style, U32 screen);
    virtual void SetFog(U32 state, U32 screen);
    virtual void SetFogColor(const GEColor &color, U32 screen);
    virtual void SetFogRange(float start, float end, U32 screen);
    virtual void SetFogType(U32 type, U32 screen);
    virtual void SetFogValue(float value, U32 screen);
    virtual void SetLighting(U32 state, U32 screen);
    virtual void SetProjectionMode(U32 mode, U32 screen);
    virtual void SetShading(U32 shading, U32 screen);
    virtual void SetShadingColorSource(U32 source, U32 screen);
    virtual void SetSpecular(U32 state, U32 screen);
    virtual void SetTexture(GETexture *texture, U32 screen) = 0;
    virtual void SetViewport(const GEViewport &viewport, U32 screen);
    virtual void SetWaitForVSync(bool waitForVSync, U32 screen);
    virtual void SetZBuffer(U32 state, U32 screen);
    virtual void SetZCompare(U32 state, U32 screen);
    virtual S32 ShowScene(U32 screen) = 0;
    virtual void TransformToCamera(GETerrainMesh &mesh, GEViewport &viewport, float, bool, bool) = 0;
    virtual S32 UpdateLight(U32 index, GELight &light, U32 screen) = 0;

    S32 Activate();
    S32 CreateFontBitmap(GEFont *font, U32 screen);          // the font keeps it
    S32 Draw(GELine *line, U32 screen) { return Draw(line, 1, screen); }
    S32 Draw(GEPoint *point, U32 screen) { return Draw(point, 1, screen); }
    // how wide the sphere around a model is on the screen
    float GetPixelSize(GEModel *model, GEViewport *viewport, GETransformation &transform, float scale,
                       bool orthographic);
    float GetPixelSize(const GEPhysicalModel &model, GEViewport &viewport, bool orthographic);

    static GERasterizer *GetActiveRasterizer() { return sActiveRasterizer; }
    static GERasterizer *GetRasterizer(U32 index) { return sRasterizers[index]; }
    static U32 GetRasterizerCount() { return sRasterizers.size(); }
    static std::vector<GERasterizer *> &GetRasterizers() { return sRasterizers; }     // (our name)

    const GEColor &GetAmbientColor() const { return mAmbientColor; }
    float GetAmbientIntensity() const { return mAmbientIntensity; }
    const GEColor &GetComputedAmbientColor() const { return mComputedAmbientColor; }
    U32 GetCulling() const { return mCulling; }
    bool GetIsActivated() const { return mIsActivated; }
    bool GetIsPolyAreaProfiling() { return mIsPolyAreaProfiling; }
    const UString &GetName() const { return mName; }
    U32 GetScreenCount() const { return mScreens.size(); }
    U32 GetScreenID() const { return mScreenID; }

    U32 GetAlphaTesting(U32 screen) const { return mScreens[screen]->mAlphaTesting; }
    U32 GetAlphaTestingCompareState(U32 screen) const { return mScreens[screen]->mAlphaTestingCompareState; }
    float GetAlphaTestingRefValue(U32 screen) const { return mScreens[screen]->mAlphaTestingRefValue; }
    U32 GetAntiAliasing(U32 screen) const { return mScreens[screen]->mAntiAliasing; }
    void GetBlending(U32 &source, U32 &destination, U32 screen) const
    {
        source = mScreens[screen]->mBlendingSource;
        destination = mScreens[screen]->mBlendingDestination;
    }
    U32 GetColorKeying(U32 screen) const { return mScreens[screen]->mColorKeying; }
    U32 GetDithering(U32 screen) const { return mScreens[screen]->mDithering; }
    U32 GetDrawStyle(U32 screen) const { return mScreens[screen]->mDrawStyle; }
    float GetDrawnPolyAreaPerFrame(U32 screen) const { return mScreens[screen]->mDrawnPolyAreaPerFrame; }
    float GetDrawnPolyAreaPerSecond(U32 screen) const { return mScreens[screen]->mDrawnPolyAreaPerSecond; }
    float GetDrawnPolysPerFrame(U32 screen) const { return mScreens[screen]->mDrawnPolysPerFrame; }
    float GetDrawnPolysPerSecond(U32 screen) const { return mScreens[screen]->mDrawnPolysPerSecond; }
#if defined(GERASTERIZER_GETFOG_IMPORTED) && !defined(PORT)
    U32 GetFog(U32 screen) const;                       // some of the game's files call lle's
#else
    U32 GetFog(U32 screen) const { return mScreens[screen]->mFog; }
#endif
    void GetFogAttributes(GERFogAttributes &attributes, U32 screen) const
    {
        attributes.mType = mScreens[screen]->mFogAttributes.mType;
        attributes.mValue = mScreens[screen]->mFogAttributes.mValue;
        attributes.mColor = mScreens[screen]->mFogAttributes.mColor;
        attributes.mStart = mScreens[screen]->mFogAttributes.mStart;
        attributes.mEnd = mScreens[screen]->mFogAttributes.mEnd;
        attributes.mInverseRange = mScreens[screen]->mFogAttributes.mInverseRange;
    }
    float GetFramesPerSecond(U32 screen) const { return mScreens[screen]->mFramesPerSecond; }
    bool GetIsScreenActivated(U32 screen) const { return mScreens[screen]->mIsActivated; }
    U32 GetLighting(U32 screen) const { return mScreens[screen]->mLighting; }
    GESurface *GetPrimarySurface(U32 screen) const { return mScreens[screen]->mPrimarySurface; }
    GESurface *GetRenderTarget(U32 screen) const { return mScreens[screen]->mRenderTarget; }
    float GetScenePolysPerFrame(U32 screen) const { return mScreens[screen]->mScenePolysPerFrame; }
    float GetScenePolysPerSecond(U32 screen) const { return mScreens[screen]->mScenePolysPerSecond; }
    GEScreen *GetScreen(U32 screen) const { return mScreens[screen]->mScreen; }
    GESurface *GetSecondarySurface(U32 screen) const { return mScreens[screen]->mSecondarySurface; }
    U32 GetShading(U32 screen) const { return mScreens[screen]->mShading; }
    U32 GetSpecular(U32 screen) const { return mScreens[screen]->mSpecular; }
    GETextureManager *GetTextureManager(U32 screen) const { return mScreens[screen]->mScreen->GetTextureManager(); }
    float GetTotalTextureChangesPerFrame(U32 screen) const { return mScreens[screen]->mTextureChangesPerFrame; }
    GEViewport &GetViewport(U32 screen) const { return *mScreens[screen]; }
    GEWindow *GetWindow(U32 screen) const { return mScreens[screen]->mWindow; }
    U32 GetZBuffer(U32 screen) const { return mScreens[screen]->mZBuffer; }
    U32 GetZCompare(U32 screen) const { return mScreens[screen]->mZCompare; }

    void SetPolyAreaProfiling(bool isProfiling) { mIsPolyAreaProfiling = isProfiling; }
    void SetScreenID(U32 id) { mScreenID = id; }
    void SetWaterRippleEffect(float first, float second, float third)
    {
        mWaterRipple1 = first;
        mWaterRipple2 = second;
        mWaterRipple3 = third;
    }

protected:
    GERasterizer(const UString &name);
    virtual ~GERasterizer();

    virtual S32 ActivateRasterizer() = 0;
    virtual S32 ActivateTheScreen(U32 screen, GESurface *primary, GESurface *secondary, GETextureManager *manager,
                                  GEWindow *window) = 0;
    virtual S32 CreateTextureHandle(GETexture *texture) = 0;
    virtual S32 DemoteTexture(GETexture *texture) = 0;
    virtual void DestroyTextureHandle(GETexture *texture) = 0;
    // a model with those below it, once the states are set
    virtual S32 DrawModelHierarchy(GEModel *model, U32 screen, float lodScale, bool orthographic) = 0;
    virtual S32 PromoteTexture(GETexture *texture) = 0;
    virtual void SetRenderTarget(GESurface *surface, U32 screen) = 0;

    void AddToDrawnPolyArea(float area, U32 screen) { mScreens[screen]->mDrawnPolyArea += area; }
    void AddToDrawnPolyCount(U32 count, U32 screen) { mScreens[screen]->mDrawnPolyCount += count; }
    // whether any of a model can be seen, and whether some of it can't. They
    // set the model's flags for the planes that cut it
    void IsOrthographicModelVisible(GEModel *model, GEViewport *viewport, GETransformation &transform, bool &isVisible,
                                    bool &isClipped);
    void IsPerspectiveModelVisible(GEModel *model, float scale, GEViewport *viewport, GETransformation &transform,
                                   bool &isVisible, bool &isClipped);

    // the models above the one being drawn. The fields' names are ours
    struct TransformStack {
        GETransformation *mTransform;
        float mScale;
    };
    static std::vector<TransformStack> sTransformStack;

    friend class GETexture;
    friend LLE_API S32 GEInitialize(FSFileSpec &directory, HINSTANCE__ *const instance);
    friend void GEShutdown(bool isNormal);

    GEColor mAmbientColor;
    GEColor mComputedAmbientColor;  // times the intensity
    std::vector<Screen *> mScreens;
    GEFont *mFont;                  // for messages; the names of the two are ours
    GEText *mText;
    U32 mFieldAt34;                 // not set nor read in lle
    TSCriticalSection *mDrawingAccess;
    float mAmbientIntensity;
    float mWaterRipple1;            // how fast the waves go (DX7Rasterizer::TransformToCamera)
    float mWaterRipple2;            // how high they are
    float mWaterRipple3;            // how much the ground under them seems to move
    U32 mCulling;
    bool mIsPolyAreaProfiling;
    bool mIsActivated;
    UString mName;
    U32 mScreenID;                  // GEMaterial has as many textures, and one more

    static std::vector<GERasterizer *> sRasterizers;
    static GERasterizer *sActiveRasterizer;
};

ASSERT_SIZE(GERasterizer, 0x68);

#endif
