// What draws for the renderer: one kind of vertex, one texture, and Direct3D 7's states as src/dx7 sets them. The
// renderer (Rasterizer.h) turns the engine's models, ground and pictures into calls of this. Without a device it draws
// nothing.
#ifndef TD_RENDER_DEVICE_H
#define TD_RENDER_DEVICE_H

#include "Arrays.h"

class RenderSurface;

// A matrix for a column vector, a column after the other.
struct RenderMatrix {
    float mElements[16];
};

struct RenderLight {
    bool mIsOn;
    bool mIsDirectional;        // or at a point
    float mPosition[3];
    float mToLight[3];          // the way to a directional one
    float mColor[3];
    float mAttenuation[3];
    float mRange;
};

enum { kRenderLights = 8 };

enum { kRenderTriangles, kRenderLines, kRenderPoints };

// The states' values are GERasterizer.h's, the texture's GETexture.h's.
// what a draw has to do with shadows
enum { kShadowNone, kShadowCast, kShadowReceive };

struct RenderState {
    RenderSurface *mTarget;
    U32 mViewport[4];           // left, top, width, height
    float mDepths[2];
    RenderMatrix mWorld;
    RenderMatrix mView;         // into the camera's space, where z is the depth
    RenderMatrix mProjection;   // depths from 0 to 1
    U32 mBlendingSource;
    U32 mBlendingDestination;
    U32 mZBuffer;
    U32 mZCompare;
    U32 mCulling;
    bool mIsAlphaTested;
    U32 mAlphaCompare;
    float mAlphaReference;
    bool mHasFog;
    float mFogColor[3];
    float mFogStart;
    float mFogEnd;
    bool mIsLit;
    float mAmbient[3];
    float mMaterial[4];         // ambient and diffuse at once
    bool mIsMaterialUsed;       // or the vertices' colors
    RenderLight mLights[kRenderLights];
    RenderSurface *mTexture;    // or NULL
    U32 mColorMode;
    U32 mAlphaMode;
    U32 mAddressing;
    U32 mMinFilter;
    U32 mMagFilter;
    U32 mMipFilter;
    float mMipBias;
    bool mIsLitFinely;          // for each pixel
    U32 mShadow;
    RenderMatrix mToShadow;     // from the camera's space to the shadows' picture, for kShadowReceive
    float mShadowRest;          // of the color, where there is no light, for what isn't lit here
    float mShadowEnd;           // how far there are any
    float mShadowBlur;          // the width of their edges, as a share of the picture
    bool mIsWater;              // with waves, which need the rest
    float mSeconds;
    RenderMatrix mFromView;     // from the camera's space to the world
    float mToSun[3];
    float mSunColor[3];
    float mSkyColors[2][3];     // at the horizon, and above
    bool mIsKeyed;              // texels of the transparent color aren't drawn
};

class RenderDevice {
public:
    virtual ~RenderDevice() {}

    // Around everything else, for the thread that draws; they can be nested.
    virtual void Enter() = 0;
    virtual void Leave() = 0;

    // Empties the shadows' picture, which is a square of so many pixels; 0 if there can't be one
    virtual U32 BeginShadows() = 0;
    // indices may be NULL. With kShadowCast mTarget and mViewport don't matter
    virtual void Draw(const RenderState &state, U32 kind, const RenderVertex *vertices, U32 vertexCount,
                      const U16 *indices, U32 indexCount) = 0;
    virtual void Clear(RenderSurface *target, S32 left, S32 top, S32 right, S32 bottom, const float *color) = 0;
    virtual void ClearDepth(RenderSurface *target, S32 left, S32 top, S32 right, S32 bottom, float depth) = 0;
    // what was drawn on a surface, into its memory
    virtual void Read(RenderSurface *surface) = 0;
    // two surfaces' pictures change places, but not their depths
    virtual void Exchange(RenderSurface *first, RenderSurface *second) = 0;
    virtual void Show(RenderSurface *surface, bool waitsForVSync) = 0;
    // a surface that is no more, on any thread
    virtual void Forget(RenderSurface *surface) = 0;
};

// The one that the renderer uses; NULL for none.
extern RenderDevice *gRenderDevice;

#endif
