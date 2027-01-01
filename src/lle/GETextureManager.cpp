#include "GETextureManager.h"

#include "../common/Edition.h"
#include "ErrorSystem.h"
#include "FSPath.h"
#include "GEScreen.h"
#include "TSScheduler.h"

#include <vector>

static U32 sMadeTextureCount = 0;

#ifdef PORT
bool HasEnding(const UString &name, const char *ending)
{
    size_t length = strlen(name), had = strlen(ending);
    return length >= had && _stricmp((const char *)name + length - had, ending) == 0;
}
#endif

// The original looks up the names of a file that failed, for a message that
// isn't in this build.
static inline void ReportFile(const UString &volume, const UString &directory, const UString &file) {}

GETextureManager::GETextureManager(FSPath *path)
{
    mTexturePath = path;
    mScreen = 0;
    mMemoryFootprint = 0;
    if (mTexturePath != 0)
        mTexturePath->Reference();
    ES_VERIFY_AT(ES_SOURCE("Graphics Engine\\GETextureManager.cpp"), 44,
                 TSScheduler::CreateCriticalSection(this->mCriticalSection) == keseOK);
}

GETextureManager::~GETextureManager()
{
    RemoveAllTextures();
    if (mTexturePath != 0)
        mTexturePath->Dereference();
    TSScheduler::DestroyCriticalSection(mCriticalSection);
}

void GETextureManager::DumpAllLoadedMedia(FSFileSpec &file)
{
    TextureMap::iterator i;

    mCriticalSection->Enter();
    fprintf(file, "\n\n*********Texture Manager - Current Loaded Files In Memory*********\n\n");
    for (i = mTextures.begin(); i != mTextures.end(); ++i)
        fprintf(file, "The %s texture file is loaded in memory with a reference count of %d.\n",
                (const char *)i->first, i->second->GetReferenceCount());
    mCriticalSection->Leave();
}

#ifdef PORT
// The Art of Conquest has most of its textures as plain pictures, which come before the other kind, wherever that is, and some of
// its names have the ending (aoc's lle:10033cd4)
UString GETextureManager::GetPathOf(const UString &name)
{
    UString path = name + ".sst";
    if (!IsConquest())
        return path;
    if (HasEnding(name, ".sst"))
        return name;
    UString picture = name + ".tga";
    FSFileSpec *file = 0;
    mCriticalSection->Enter();
    bool isPicture = mTextures.find(picture) != mTextures.end();
    if (!isPicture && mTextures.find(path) == mTextures.end())
        isPicture = mTexturePath->FindFile(picture, file) == keseOK;
    mCriticalSection->Leave();
    delete file;
    return isPicture ? picture : path;
}
#endif

GETexture *GETextureManager::LoadTexture(const UString &name, const GETextureDescription &description)
{
#ifdef PORT
    UString path = GetPathOf(name);
#else
    UString path = name + ".sst";
#endif
    GESurfaceDescription surface;
    GETexture *texture = 0;
    FSFileSpec *file = 0;
    TextureMap::iterator i;

    mCriticalSection->Enter();
    i = mTextures.find(path);
    if (i != mTextures.end())
        texture = i->second;
    else if (mTexturePath->FindFile(path, file) == keseOK) {
        if (file->Open(kfsaRead) == keseOK) {
            if (description.mPixelDepth == 16) {
                surface.mPixelDepth = 16;
                surface.mPixelFormat = description.mHasAlpha ? kPixelFormatA4R4G4B4 : kPixelFormatR5G6B5;
            } else {
                surface.mPixelFormat = kPixelFormatA8R8G8B8;
                surface.mPixelDepth = 32;
                surface.mIgnoresAlpha = !description.mHasAlpha;
            }
            surface.mVolatility = description.mVolatility;
            surface.mIs3DRenderable = description.mIs3DRenderable;
            surface.mIsTransparencyEnabled = description.mIsTransparencyEnabled;
            texture = new GETexture(this);
            if (texture->Load(*file, surface, mScreen, description.mCreateMIPMaps, description.mMipLevelsToDrop,
                              description.mFrameFormat) == keseOK) {
                mTextures[path] = texture;
                mMemoryFootprint += texture->GetAllocatedSize();
                texture->mIsManaged = true;
            } else {
                ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
                texture->UReferenceCounter::Dereference();
                texture = 0;
            }
            if (file->Close() != keseOK)
                ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
        } else
            ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
        delete file;
    }
    mCriticalSection->Leave();
    return texture;
}

GETexture *GETextureManager::MakeTexture(GESurface *surface)
{
    UString name;
    GETexture *texture;

    mCriticalSection->Enter();
    texture = new GETexture(surface, this);
    sprintf(name, "GETextureManager::MakeTexture(%d)", sMadeTextureCount++);
    mTextures[name] = texture;
    texture->SetStageAlphaMode(kStageModulate, kAllStages);
    texture->SetStageColorMode(kStageModulate, kAllStages);
    texture->SetStageMinFilterMode(kFilterLinear, kAllStages);
    texture->SetStageMagFilterMode(kFilterLinear, kAllStages);
    texture->SetStageMipFilterMode(kFilterLinear, kAllStages);
    texture->SetStageMipMapBias(0.0f, kAllStages);
    texture->SetStageTextureAddressingMode(kAddressingClamp, kAllStages);
    texture->mIsManaged = true;
    mCriticalSection->Leave();
    return texture;
}

S32 GETextureManager::PromoteTexture(GETexture *texture)
{
    texture->SetIsPromoted(true);
    return keseOK;
}

S32 GETextureManager::ReloadTexture(const UString &name, const GETextureDescription &description)
{
    S32 result;
#ifdef PORT
    UString path = GetPathOf(name);
#else
    UString path = name + ".sst";
#endif
    GESurfaceDescription surface;
    FSFileSpec *file = 0;
    TextureMap::iterator i;

    mCriticalSection->Enter();
    i = mTextures.find(path);
    if (i != mTextures.end()) {
        GETexture *texture = i->second;
        result = mTexturePath->FindFile(path, file);
        if (result == keseOK) {
            result = file->Open(kfsaRead);
            if (result == keseOK) {
                if (description.mPixelDepth == 16) {
                    surface.mPixelDepth = 16;
                    surface.mPixelFormat = description.mHasAlpha ? kPixelFormatA4R4G4B4 : kPixelFormatR5G6B5;
                } else {
                    surface.mPixelFormat = kPixelFormatA8R8G8B8;
                    surface.mPixelDepth = 32;
                    surface.mIgnoresAlpha = !description.mHasAlpha;
                }
                surface.mVolatility = description.mVolatility;
                surface.mIs3DRenderable = description.mIs3DRenderable;
                surface.mIsTransparencyEnabled = description.mIsTransparencyEnabled;
                mMemoryFootprint -= texture->GetAllocatedSize();
                if (texture->Load(*file, surface, mScreen, description.mCreateMIPMaps, description.mMipLevelsToDrop,
                                  description.mFrameFormat) == keseOK)
                    mMemoryFootprint += texture->GetAllocatedSize();
                else
                    ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
                result = file->Close();
                if (result != keseOK)
                    ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
            } else
                ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
            delete file;
        }
    } else
        result = kErrorNotFound;
    mCriticalSection->Leave();
    return result;
}

S32 GETextureManager::RefreshAllTextures()
{
    S32 result = keseOK;
    std::vector<GETexture *> frames;
    GESurfaceDescription description;
    TextureMap::iterator i;
    FSFileSpec *file = 0;

    mCriticalSection->Enter();
    for (i = mTextures.begin(); i != mTextures.end(); ++i) {
        GETexture *texture = i->second;
        if (mTexturePath->FindFile(i->first, file) == keseOK) {
            result = file->Open(kfsaRead);
            if (result == keseOK) {
                GESurface *surface = texture->mSurface;
                U32 j;

                description.mPixelFormat = surface->GetPixelFormat();
                description.mPixelDepth = surface->GetPixelDepth();
                description.mVolatility = surface->GetSurfaceVolatility();
                description.mIs3DRenderable = surface->GetIs3DRenderable();
                description.mIsTransparencyEnabled = surface->GetIsTransparencyEnabled();
                // the images' modes are lost with them
                if (texture->mFrameCount > 1) {
                    if (texture->mFrameCount > frames.size())
                        frames.resize(texture->mFrameCount, 0);
                    for (j = 1; j < texture->mFrameCount; j++) {
                        frames[j] = texture->GetFrameTexture(j);
                        frames[j]->Reference();
                    }
                }
                bool createMIPMaps = texture->GetCreateMIPMaps();
                U32 mipLevelsToDrop = texture->GetNumMipLevelsToDrop();
                U32 frameFormat = texture->GetFrameFormat();
                if (texture->Load(*file, description, mScreen, createMIPMaps, mipLevelsToDrop, frameFormat) != keseOK)
                    ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
                if (texture->mFrameCount > 1)
                    for (j = 1; j < texture->mFrameCount; j++) {
                        texture->SetStageAlphaMode(frames[j]->GetStage()->mAlphaMode, kAllStages);
                        texture->SetStageColorMode(frames[j]->GetStage()->mColorMode, kAllStages);
                        texture->SetStageMagFilterMode(frames[j]->GetStage()->mMagFilterMode, kAllStages);
                        texture->SetStageMinFilterMode(frames[j]->GetStage()->mMinFilterMode, kAllStages);
                        texture->SetStageMipFilterMode(frames[j]->GetStage()->mMipFilterMode, kAllStages);
                        texture->SetStageMipMapBias(frames[j]->GetStage()->mMipMapBias, kAllStages);
                        texture->SetStageTextureAddressingMode(frames[j]->GetStage()->mTextureAddressingMode,
                                                               kAllStages);
                        frames[j]->Dereference();
                    }
                result = file->Close();
                if (result != keseOK)
                    ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
            } else
                ReportFile(file->GetVolume(), file->GetDirectory(), file->GetFile());
            delete file;
        } else
            result = texture->Recreate(mScreen);
    }
    mCriticalSection->Leave();
    return result;
}

S32 GETextureManager::RemoveAllTextures()
{
    S32 result = keseOK;
    TextureMap::iterator i;

    mCriticalSection->Enter();
    for (i = mTextures.begin(); i != mTextures.end();) {
        GETexture *texture = i->second;
        if (texture->GetReferenceCount() == 1) {
            mMemoryFootprint -= texture->GetAllocatedSize();
            texture->UReferenceCounter::Dereference();
            i = mTextures.erase(i);
        } else {
            result = kErrorRunning;
            ++i;
        }
    }
    mCriticalSection->Leave();
    return result;
}

S32 GETextureManager::RemoveTexture(GETexture *texture)
{
    S32 result = kErrorNotFound;
    TextureMap::iterator i;

    mCriticalSection->Enter();
    for (i = mTextures.begin(); i != mTextures.end(); ++i)
        if (i->second == texture) {
            if (texture->GetReferenceCount() == 1) {
                mMemoryFootprint -= texture->GetAllocatedSize();
                texture->UReferenceCounter::Dereference();
                i = mTextures.erase(i);
                result = keseOK;
            } else
                result = kErrorRunning;
            break;
        }
    mCriticalSection->Leave();
    return result;
}

void GETextureManager::SetTexturePath(FSPath *path)
{
    if (mTexturePath != 0)
        mTexturePath->Dereference();
    mTexturePath = path;
    if (path != 0)
        path->Reference();
}

void GETextureManager::UpdateMIPFilterMode(U32 mode)
{
    TextureMap::iterator i;

    mCriticalSection->Enter();
    for (i = mTextures.begin(); i != mTextures.end(); ++i)
        if (i->second->GetStage()->mMipFilterMode != kFilterPoint)
            i->second->SetStageMipFilterMode(mode, kAllStages);
    mCriticalSection->Leave();
}
