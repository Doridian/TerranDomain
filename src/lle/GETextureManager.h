// GETextureManager: a screen's textures by their file's name, each loaded once
// (lle's exports).
#ifndef LLE_GETEXTUREMANAGER_H
#define LLE_GETEXTUREMANAGER_H

#include "GETexture.h"
#include "TSLocks.h"
#include "UString.h"

#include <map>

class FSPath;

struct GETextureDescription {
    U32 mVolatility;
    U32 mFrameFormat;
    U32 mPixelDepth;                // 16, or anything else for 32 bits
    S32 mMipLevelsToDrop;
    bool mIs3DRenderable;
    bool mIsTransparencyEnabled;
    bool mHasAlpha;
    bool mCreateMIPMaps;
};

ASSERT_SIZE(GETextureDescription, 0x14);

class LLE_API GETextureManager {
public:
    GETextureManager(FSPath *path);
    ~GETextureManager();

    void DumpAllLoadedMedia(FSFileSpec &file);
    U32 GetMemoryFootprint() { return mMemoryFootprint; }
    GEScreen *GetScreen() const { return mScreen; }
    U32 GetTextureCount() { return mTextures.size(); }
    FSPath *GetTexturePath() { return mTexturePath; }
    void SetScreen(GEScreen *screen) { mScreen = screen; }
    void SetTexturePath(FSPath *path);

    // the name without the .sst; 0 if it can't be loaded
    GETexture *LoadTexture(const UString &name, const GETextureDescription &description);
    GETexture *MakeTexture(GESurface *surface);
    S32 ReloadTexture(const UString &name, const GETextureDescription &description);
    S32 RefreshAllTextures();                   // from their files, after the screen's mode has changed
    // both leave alone what others hold a reference to
    S32 RemoveAllTextures();
    S32 RemoveTexture(GETexture *texture);
    void UpdateMIPFilterMode(U32 mode);         // for those that filter between levels

private:
    friend class GETexture;

    S32 PromoteTexture(GETexture *texture);

    typedef std::map<UString, GETexture *> TextureMap;

    TextureMap mTextures;
    TSCriticalSection *mCriticalSection;
#ifdef PORT
    UString GetPathOf(const UString &name);      // the file with a texture
#endif
    FSPath *mTexturePath;
    GEScreen *mScreen;
    U32 mMemoryFootprint;                       // in bytes
};

ASSERT_SIZE(GETextureManager, 0x1c);

inline S32 GETexture::Promote()
{
    if (GetIsPromoted())
        return 0;
    return mManager->PromoteTexture(mFrameTexture);
}

#ifdef PORT
bool HasEnding(const UString &name, const char *ending);         // case doesn't matter
#endif

#endif
