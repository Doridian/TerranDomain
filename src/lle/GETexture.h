// GETexture: a texture, of one image or several, and how it's laid on (lle's
// exports). docs/FORMATS.md has its file, .sst. The images are textures
// themselves, the first one the texture itself, or lie on one large surface.
#ifndef LLE_GETEXTURE_H
#define LLE_GETEXTURE_H

#include "GESurface.h"
#include "GETextureCoordinate.h"
#include "UReferenceCounter.h"

class GERasterizer;
class GEScreen;
class GETexture;
class GETextureManager;

// The values are what dx7 makes of them (dx7:1000b34c); the names are ours.
// How a pixel's colour, or its opacity, comes about
enum {
    kStageDiffuse = 0,              // the vertices' only
    kStageTexture = 1,              // the texture's only
    kStageModulate = 2,             // one times the other
    kStageModulateCurrent = 3       // the same, for the first stage
};
// outside of 0 to 1
enum {
    kAddressingClamp = 0,
    kAddressingMirror = 1,
    kAddressingWrap = 2
};
enum {
    kFilterPoint = 0,               // for MIP maps: only the largest
    kFilterLinear = 1,              // for MIP maps: the nearest one
    kFilterBest = 2                 // anisotropic for min, cubic for mag, and between two MIP maps
};
// where the images are
enum {
    kFramesAsTextures = 0,
    kFramesOnOneSurface = 1         // in a square of 1, 4, 16... of them
};

enum {
    kAllStages = 0xffffffff         // there is only one
};

struct GETStage {
    GETexture *mTexture;
    U32 mColorMode;
    U32 mAlphaMode;
    U32 mTextureAddressingMode;
    U32 mMinFilterMode;
    U32 mMagFilterMode;
    U32 mMipFilterMode;
    float mMipMapBias;
};

ASSERT_SIZE(GETStage, 0x20);

class LLE_API GETexture : public UReferenceCounter {
    friend class GETextureManager;  // makes them

public:
    void Dereference();             // takes it out of its manager, too

    U32 GetAllocatedSize();
    bool GetCreateMIPMaps() const { return mCreateMIPMaps; }
    void *GetData() { return mFrameTexture->mData; }
    U32 GetFrame() const { return mFrame; }
    U32 GetFrameCount() const { return mFrameCount; }
    KEPT GetFrameHeight() const { return mFrameTexture->mSurface->GetHeight() * mFrameUVSize; }
    GESurface *GetFrameSurface() const { return mFrameTexture->mSurface; }
    GETexture *GetFrameTexture(U32 frame) const { return mFrameFormat == kFramesAsTextures ? mFrames[frame] : mFrames[0]; }
    const GETextureCoordinate &GetFrameTopLeftCorner() const { return mFrameTopLeftCorner; }
    float GetFrameUVSize() const { return mFrameUVSize; }
    KEPT GetFrameWidth() const { return mFrameTexture->mSurface->GetWidth() * mFrameUVSize; }
    U32 GetHeight() const { return mSurface->GetHeight(); }
    bool GetIsCompressed() const { return mFrameTexture->mIsCompressed; }
    bool GetIsPromoted() const { return mFrameTexture->mIsPromoted; }
    U32 GetMipLevelCount() const { return mMipLevelCount; }
    U32 GetNumMipLevelsToDrop() const { return mNumMipLevelsToDrop; }
    U32 GetPixelFormat() const { return mFrameTexture->mSurface->GetPixelFormat(); }
    GEScreen *GetScreen() const { return mScreen; }
    const GETStage *GetStage() const { return &mStage; }
    GETexture *GetStageTexture(U32 stage) const { return mStage.mTexture; }
    GESurface *GetSurface() const { return mSurface; }
    U32 GetWidth() const { return mSurface->GetWidth(); }
    bool HasChanged() const { return mHasChanged; }

    S32 Demote();
    S32 Lock(unsigned char *&memory, U32 &bytesPerRow);
    S32 Promote();
    S32 Recreate(GEScreen *screen);             // an empty surface of the same kind
    S32 Save(FSFileSpec &file, unsigned char kind, S32);
    void SetData(void *data) { mFrameTexture->mData = data; }
    void SetFrame(U32 frame);
    void SetHasChanged() { mHasChanged = true; }
    S32 SetSurface(GESurface *surface);         // takes a reference of its own
    S32 Unlock();
    void ValidateChanges() { mHasChanged = false; }

    // of all images
    void SetStageAlphaMode(U32 mode, U32 stage);
    void SetStageColorMode(U32 mode, U32 stage);
    void SetStageMagFilterMode(U32 mode, U32 stage);
    void SetStageMinFilterMode(U32 mode, U32 stage);
    void SetStageMipFilterMode(U32 mode, U32 stage);
    void SetStageMipMapBias(float bias, U32 stage);
    void SetStageTexture(GETexture *texture, U32 stage);
    void SetStageTextureAddressingMode(U32 mode, U32 stage);

protected:
    virtual ~GETexture();

private:
    GETexture(GETextureManager *manager);
    GETexture(GESurface *surface, GETextureManager *manager);

    U32 GetFrameFormat() const { return mFrameFormat; }
    S32 Load(FSFileSpec &file, GESurfaceDescription &description, GEScreen *screen, bool createMIPMaps,
             S32 mipLevelsToDrop, U32 frameFormat);
    void SetIsPromoted(bool isPromoted) { mIsPromoted = isPromoted; }

    bool mIsManaged;                            // its manager has it
    GETStage mStage;
    GETextureCoordinate mFrameTopLeftCorner;    // the current image's
    GEScreen *mScreen;
    GESurface *mSurface;
    GETexture *mFrameTexture;                   // the one with the current image, or itself
    GETexture **mFrames;                        // or 0
    GETextureManager *mManager;
    void *mData;                                // for the renderer
    float mFrameUVSize;                         // an image's part of the width
    U32 mFrameFormat;
    U32 mFrame;
    U32 mFrameCount;
    U32 mFramesPerRow;
    U32 mMipLevelCount;
    U32 mNumMipLevelsToDrop;
    bool mIsCompressed;
    bool mIsPromoted;
    bool mHasChanged;                           // the renderer has to set it anew
    bool mCreateMIPMaps;

    static GERasterizer *sRasterizer;

#ifdef PORT
    U32 mNumber;                                // in the order in which they were made
    friend bool GEIsTextureBefore(const GETexture *first, const GETexture *second);
#endif
};

ASSERT_SIZE(GETexture, 0x6c);

#endif
