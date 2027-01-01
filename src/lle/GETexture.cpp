#include "GETexture.h"

#include "ErrorSystem.h"
#include "FSMemoryFile.h"
#include "GERasterizer.h"
#include "GETextureManager.h"

#include <math.h>

#pragma pack(push, 1)
// docs/FORMATS.md, "Textures"
struct SSTHeader {
    bool mIsCompressed;
    unsigned char mMipLevelCount;
    U32 mFrameCount;
    U32 mWidth;
    U32 mHeight;
};
#pragma pack(pop)

GERasterizer *GETexture::sRasterizer;

// What kind of picture comes next, in GETexture::Load
#ifdef PORT
#define READ_KIND() (isPicture ? keseOK : source->Read(kind))
#else
#define READ_KIND() source->Read(kind)
#endif

#ifdef PORT
#include <atomic>

static std::atomic<U32> sTexturesMade(0);

bool GEIsTextureBefore(const GETexture *first, const GETexture *second)
{
    if (first == NULL || second == NULL || first->mNumber == second->mNumber)
        return std::less<const GETexture *>()(first, second);       // the tests' (tests/lle/) have no number
    return first->mNumber < second->mNumber;
}
#endif

GETexture::GETexture(GETextureManager *manager)
{
#ifdef PORT
    mNumber = sTexturesMade++;
#endif
    sRasterizer = GERasterizer::GetActiveRasterizer();
    mManager = manager;
    mScreen = 0;
    mSurface = 0;
    mFrameUVSize = 1.0f;
    mData = 0;
    mIsCompressed = false;
    mIsPromoted = false;
    mHasChanged = true;
    mFrameCount = 1;
    mFramesPerRow = 1;
    mFrameFormat = kFramesOnOneSurface;
    mFrames = 0;
    mFrameTexture = this;
    mFrame = 0;
    mMipLevelCount = 0;
    mNumMipLevelsToDrop = 0;
    mStage.mTexture = this;
    mStage.mColorMode = kStageTexture;
    mStage.mAlphaMode = kStageTexture;
    mStage.mTextureAddressingMode = kAddressingClamp;
    mStage.mMinFilterMode = kFilterPoint;
    mStage.mMagFilterMode = kFilterPoint;
    mStage.mMipFilterMode = kFilterLinear;
    mStage.mMipMapBias = 0.0f;
    mIsManaged = false;
}

GETexture::GETexture(GESurface *surface, GETextureManager *manager)
{
#ifdef PORT
    mNumber = sTexturesMade++;
#endif
    sRasterizer = GERasterizer::GetActiveRasterizer();
    mManager = manager;
    mSurface = surface;
    surface->Reference();
    mScreen = surface->GetParentScreen();
    mFrameUVSize = 1.0f;
    mData = 0;
    mIsCompressed = false;
    mIsPromoted = false;
    mHasChanged = true;
    mFrameCount = 1;
    mFramesPerRow = 1;
    mFrameFormat = kFramesOnOneSurface;
    mFrames = 0;
    mFrameTexture = this;
    mFrame = 0;
    mMipLevelCount = 0;
    mNumMipLevelsToDrop = 0;
    mStage.mTexture = this;
    mStage.mColorMode = kStageTexture;
    mStage.mAlphaMode = kStageTexture;
    mStage.mTextureAddressingMode = kAddressingClamp;
    mStage.mMinFilterMode = kFilterPoint;
    mStage.mMagFilterMode = kFilterPoint;
    mStage.mMipFilterMode = kFilterLinear;
    mStage.mMipMapBias = 0.0f;
    mIsManaged = false;
    sRasterizer->CreateTextureHandle(this);
}

GETexture::~GETexture()
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 1; i < mFrameCount; i++)
            ((UReferenceCounter *)mFrames[i])->Dereference();
        SetFrame(0);
        if (mFrames != 0)
            delete[] mFrames;
    }
    sRasterizer->DestroyTextureHandle(this);
    if (mSurface != 0) {
        mSurface->Dereference();
        mSurface = 0;
    }
}

// the manager's own reference is the last but one
void GETexture::Dereference()
{
    if (GetReferenceCount() > 2)
        UReferenceCounter::Dereference();
    else {
        if (GetReferenceCount() > 1)
            UReferenceCounter::Dereference();
        if (mIsManaged)
            mManager->RemoveTexture(this);
    }
}

U32 GETexture::GetAllocatedSize()
{
    U32 size = mSurface->GetAllocatedSize();
    if (mFrameFormat == kFramesAsTextures)
        size *= mFrameCount;
    return size;
}

// the renderer throws textures out by itself
S32 GETexture::Demote()
{
    return keseOK;
}

S32 GETexture::Lock(unsigned char *&memory, U32 &bytesPerRow)
{
    S32 result = mSurface->Lock();
    if (result == keseOK) {
        memory = mSurface->GetMemoryAddress();
        bytesPerRow = mSurface->GetBytesPerRow();
    }
    return result;
}

// Reads every image from the file. The description is the game's wish, and is
// left with what the surfaces are.
S32 GETexture::Load(FSFileSpec &file, GESurfaceDescription &description, GEScreen *screen, bool createMIPMaps,
                    S32 mipLevelsToDrop, U32 frameFormat)
{
    S32 result;
    FSMemoryFile memory(1000, true, true);
    FSFileSpec *source;
    GERectangle from;
    GERectangle to;
    GESurfaceDescription full;
    GESurfaceDescription reduced;
    GESurface *surface;
    GESurface *sheet;
    GESurface *smaller;
    SSTHeader header;
    U32 length;
    S32 level;
    U32 i;
    unsigned char kind;
    S32 levelCount = 0;
    bool haveFrames = true;

    if (dynamic_cast<FSMemoryFile *>(&file) == 0 && file.GetLength(length) == keseOK) {
        memory.Load(file, length);
        source = &memory;
    } else
        source = &file;
    if (mSurface != 0) {
        mSurface->Dereference();
        mSurface = 0;
    }
    if (mFrameFormat == kFramesAsTextures) {
        for (i = 1; i < mFrameCount; i++)
            mFrames[i]->Dereference();
        if (mFrames != 0) {
            delete[] mFrames;
            mFrames = 0;
        }
    }
    mNumMipLevelsToDrop = mipLevelsToDrop;
    mCreateMIPMaps = createMIPMaps;
#ifdef PORT
    // one of The Art of Conquest's: only the picture, whose own header has its size (aoc's lle:10032ec4)
    bool isPicture = HasEnding(file.GetFile(), ".tga");
    if (isPicture) {
        unsigned char own[18];
        result = source->Read(own, sizeof(own), length);
        if (result != keseOK || length != sizeof(own))
            return result;
        source->SetPosition(0, kFSFromStart, false);
        header.mIsCompressed = false;
        header.mMipLevelCount = 1;
        header.mFrameCount = 1;
        header.mWidth = own[12] | own[13] << 8;
        header.mHeight = own[14] | own[15] << 8;
        kind = kImageFileTGA;
    } else {
#endif
    result = source->Read((unsigned char *)&header, sizeof(header), length);
    if (result != keseOK || length != sizeof(header))
        return result;
#ifdef PORT
    }
#endif
    if (frameFormat == kFramesAsTextures) {
        mFrameFormat = kFramesAsTextures;
        mFrames = new GETexture *[header.mFrameCount];
        if (mFrames != 0) {
            mFrames[0] = this;
            mFrameTexture = this;
            for (i = 1; i < header.mFrameCount; i++) {
                mFrames[i] = new GETexture(mManager);
                if (mFrames[i] == 0)
                    haveFrames = false;
            }
            if (haveFrames) {
                full = description;
                full.mBackBufferCount = 0;
                full.mWidth = header.mWidth;
                full.mHeight = header.mHeight;
                S32 size = header.mWidth;
                do {
                    size >>= 1;
                    levelCount++;
                } while (size > 0);
                if (levelCount - 1 < mipLevelsToDrop)
                    mipLevelsToDrop = levelCount - 1;
                if (createMIPMaps) {
                    full.mType = kSurfaceMipMappedTexture;
                    full.mMipLevelCount = levelCount;
                } else if (mipLevelsToDrop > 0) {
                    full.mType = kSurfaceMipMappedTexture;
                    full.mMipLevelCount = mipLevelsToDrop + 1;
                } else {
                    full.mType = kSurfaceTexture;
                    full.mMipLevelCount = 1;
                }
                if (mipLevelsToDrop > 0) {
                    if (mipLevelsToDrop == levelCount - 1) {
                        reduced = full;
                        reduced.mWidth = 1;
                        reduced.mHeight = 1;
                        reduced.mType = kSurfaceTexture;
                        reduced.mMipLevelCount = 1;
                    } else {
                        if (createMIPMaps) {
                            reduced = full;
                            reduced.mWidth = header.mWidth >> mipLevelsToDrop;
                            reduced.mHeight = header.mHeight >> mipLevelsToDrop;
                            reduced.mType = kSurfaceMipMappedTexture;
                            reduced.mMipLevelCount = levelCount - mipLevelsToDrop;
                        } else {
                            reduced = full;
                            reduced.mWidth = header.mWidth >> mipLevelsToDrop;
                            reduced.mHeight = header.mHeight >> mipLevelsToDrop;
                            reduced.mType = kSurfaceTexture;
                            reduced.mMipLevelCount = 1;
                        }
                    }
                    description = reduced;
                    mMipLevelCount = reduced.mMipLevelCount;
                }
                mFrameCount = header.mFrameCount;
                for (i = 0; i < header.mFrameCount; i++) {
                    if (screen->CreateSurface(full, &surface) == keseOK && READ_KIND() == keseOK
                        && surface->Load(*source, kind) == keseOK) {
                        GESurface *current = surface;
                        for (level = 1; level < (S32)full.mMipLevelCount; level++) {
                            GESurface *next = current->GetAttachedSurface(0);
                            from.SetRight((KEPT)current->GetWidth());
                            from.SetBottom((KEPT)current->GetHeight());
                            to.SetRight((KEPT)next->GetWidth());
                            to.SetBottom((KEPT)next->GetHeight());
                            current->CopyWithFilter(next, from, to);
                            current = next;
                        }
                    }
                    if (mipLevelsToDrop > 0) {
                        if (screen->CreateSurface(reduced, &smaller) == keseOK) {
                            GESurface *current = surface;
                            GESurface *target = smaller;
                            S32 j;
                            for (j = 0; j < mipLevelsToDrop; j++)
                                current = current->GetAttachedSurface(0);
                            for (j = 0; j < (S32)mMipLevelCount;) {
                                from.SetRight((KEPT)current->GetWidth());
                                from.SetBottom((KEPT)current->GetHeight());
                                current->CopyTo(target, from, from, false);
                                j++;
                                if (j < (S32)mMipLevelCount) {
                                    current = current->GetAttachedSurface(0);
                                    target = target->GetAttachedSurface(0);
                                }
                            }
                        }
                        surface->Dereference();
                        surface = smaller;
                    }
                    result = mFrames[i]->SetSurface(surface);
                    if (result == keseOK)
                        surface->Dereference();
                }
            } else
                result = kErrorNoMemory;
        } else
            result = kErrorNoMemory;
    } else if (frameFormat == kFramesOnOneSurface) {
        U32 places;

        for (places = 1;; places <<= 2) {
            if (header.mFrameCount <= places)
                break;
        }
        mFramesPerRow = (U32)sqrt((double)places);
        mFrameTexture = this;
        mFrameFormat = kFramesOnOneSurface;
        mFrameCount = header.mFrameCount;
        mFrameUVSize = 1.0f / (KEPT)mFramesPerRow;
        mFrameTopLeftCorner.SetU(0.0f);
        mFrameTopLeftCorner.SetV(0.0f);
        description.mWidth = header.mWidth;
        description.mHeight = header.mHeight;
        description.mBackBufferCount = 0;
        if (header.mMipLevelCount > 1) {
            description.mType = kSurfaceMipMappedTexture;
            description.mMipLevelCount = header.mMipLevelCount;
        } else {
            description.mType = kSurfaceTexture;
            description.mMipLevelCount = 1;
        }
        result = screen->CreateSurface(description, &surface);
        if (result != keseOK)
            goto done;
        description.mWidth = mFramesPerRow * header.mWidth;
        description.mHeight = mFramesPerRow * header.mHeight;
        result = screen->CreateSurface(description, &sheet);
        if (result != keseOK)
            goto done;
        for (i = 0; i < header.mFrameCount; i++) {
            GESurface *current = surface;
            GESurface *target = sheet;
            for (level = 0; level < header.mMipLevelCount; level++) {
                result = READ_KIND();
                if (result != keseOK)
                    goto done;
                result = current->Load(*source, kind);
                if (result != keseOK)
                    goto done;
                from.SetLeft(0.0f);
                from.SetTop(0.0f);
                from.SetRight((KEPT)current->GetWidth());
                from.SetBottom((KEPT)current->GetHeight());
                KEPT position = ((KEPT)i / (KEPT)mFramesPerRow);
                U32 row = (U32)position;
                to.SetLeft((KEPT)current->GetWidth() * ((float)position - (KEPT)row) * (KEPT)mFramesPerRow);
                to.SetTop((KEPT)(current->GetHeight() * row));
                to.SetRight((to.GetLeft() + (KEPT)current->GetWidth()));
                to.SetBottom((KEPT)current->GetHeight() + to.GetTop());
                result = current->CopyTo(target, from, to, false);
                if (result != keseOK)
                    goto done;
                if (current->GetAttachedSurfaceCount() > 0)
                    current = current->GetAttachedSurface(0);
                if (target->GetAttachedSurfaceCount() > 0)
                    target = target->GetAttachedSurface(0);
            }
        }
        result = SetSurface(sheet);
        if (result == keseOK)
            sheet->Dereference();
    }
done:
    return result;
}

S32 GETexture::Recreate(GEScreen *screen)
{
    GESurfaceDescription description;
    mScreen = screen;
    description = mSurface->GetSurfaceDescription();
    mSurface->Dereference();
    mSurface = 0;
    return mScreen->CreateSurface(description, &mSurface);
}

S32 GETexture::Save(FSFileSpec &file, unsigned char kind, S32)
{
    S32 result;
    SSTHeader header;
    U32 written;
    bool wasOpen = file.GetIsOpen();

    if (wasOpen) {
        if (file.GetFileAccess() != kfsaWrite)
            return kErrorIncomplete;
    } else {
        result = file.Open(kfsaWrite);
        if (result != keseOK)
            return result;
    }
    header.mWidth = mSurface->GetWidth();
    header.mHeight = mSurface->GetHeight();
    header.mIsCompressed = mIsCompressed;
    header.mMipLevelCount = 1;
    header.mFrameCount = mFrameCount;
    result = file.Write((unsigned char *)&header, sizeof(header), written);
    if (result == keseOK && written == sizeof(header)) {
        for (U32 i = 0; i < header.mFrameCount; i++) {
            result = file.Write(kind);
            if (result != keseOK)
                break;
            result = GetFrameTexture(i)->GetSurface()->Save(file, kind);
            if (result != keseOK)
                break;
        }
    }
    if (!wasOpen)
        result = file.Close();
    return result;
}

void GETexture::SetStageAlphaMode(U32 mode, U32 stage)
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 0; i < mFrameCount; i++)
            if (mFrames[i]->mStage.mAlphaMode != mode) {
                mFrames[i]->mStage.mAlphaMode = mode;
                mFrames[i]->mHasChanged = true;
            }
    } else if (mStage.mAlphaMode != mode) {
        mStage.mAlphaMode = mode;
        mHasChanged = true;
    }
}

void GETexture::SetStageColorMode(U32 mode, U32 stage)
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 0; i < mFrameCount; i++)
            if (mFrames[i]->mStage.mColorMode != mode) {
                mFrames[i]->mStage.mColorMode = mode;
                mFrames[i]->mHasChanged = true;
            }
    } else if (mStage.mColorMode != mode) {
        mStage.mColorMode = mode;
        mHasChanged = true;
    }
}

void GETexture::SetStageMagFilterMode(U32 mode, U32 stage)
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 0; i < mFrameCount; i++)
            if (mFrames[i]->mStage.mMagFilterMode != mode) {
                mFrames[i]->mStage.mMagFilterMode = mode;
                mFrames[i]->mHasChanged = true;
            }
    } else if (mStage.mMagFilterMode != mode) {
        mStage.mMagFilterMode = mode;
        mHasChanged = true;
    }
}

void GETexture::SetStageMinFilterMode(U32 mode, U32 stage)
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 0; i < mFrameCount; i++)
            if (mFrames[i]->mStage.mMinFilterMode != mode) {
                mFrames[i]->mStage.mMinFilterMode = mode;
                mFrames[i]->mHasChanged = true;
            }
    } else if (mStage.mMinFilterMode != mode) {
        mStage.mMinFilterMode = mode;
        mHasChanged = true;
    }
}

void GETexture::SetStageMipFilterMode(U32 mode, U32 stage)
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 0; i < mFrameCount; i++)
            if (mFrames[i]->mStage.mMipFilterMode != mode) {
                mFrames[i]->mStage.mMipFilterMode = mode;
                mFrames[i]->mHasChanged = true;
            }
    } else if (mStage.mMipFilterMode != mode) {
        mStage.mMipFilterMode = mode;
        mHasChanged = true;
    }
}

void GETexture::SetStageMipMapBias(float bias, U32 stage)
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 0; i < mFrameCount; i++)
            if (mFrames[i]->mStage.mMipMapBias != bias) {
                mFrames[i]->mStage.mMipMapBias = bias;
                mFrames[i]->mHasChanged = true;
            }
    } else if (mStage.mMipMapBias != bias) {
        mStage.mMipMapBias = bias;
        mHasChanged = true;
    }
}

void GETexture::SetStageTextureAddressingMode(U32 mode, U32 stage)
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 0; i < mFrameCount; i++)
            if (mFrames[i]->mStage.mTextureAddressingMode != mode) {
                mFrames[i]->mStage.mTextureAddressingMode = mode;
                mFrames[i]->mHasChanged = true;
            }
    } else if (mStage.mTextureAddressingMode != mode) {
        mStage.mTextureAddressingMode = mode;
        mHasChanged = true;
    }
}

void GETexture::SetStageTexture(GETexture *texture, U32 stage)
{
    if (mFrameFormat == kFramesAsTextures) {
        for (U32 i = 0; i < mFrameCount; i++)
            if (mFrames[i]->mStage.mTexture != texture) {
                mFrames[i]->mStage.mTexture = texture;
                mFrames[i]->mHasChanged = true;
            }
    } else if (mStage.mTexture != texture) {
        mStage.mTexture = texture;
        mHasChanged = true;
    }
}

void GETexture::SetFrame(U32 frame)
{
    mFrame = frame;
    if (mFrameFormat == kFramesAsTextures)
        mFrameTexture = mFrames[frame];
    else {
        KEPT position = (KEPT)frame / (KEPT)mFramesPerRow;
        float row = (KEPT)(U32)position;
        mFrameTopLeftCorner.SetU(position - row);
        mFrameTopLeftCorner.SetV(row / (KEPT)mFramesPerRow);
    }
    mHasChanged = true;
}

S32 GETexture::SetSurface(GESurface *surface)
{
    S32 result = keseOK;
    if (surface != mSurface) {
        if (mSurface != 0) {
            sRasterizer->DestroyTextureHandle(this);
            mSurface->Dereference();
        }
        mSurface = surface;
        surface->Reference();
        mScreen = surface->GetParentScreen();
        mIsPromoted = false;
        sRasterizer->CreateTextureHandle(this);
        mHasChanged = true;
    } else
        result = kErrorAlreadyDone;
    return result;
}

S32 GETexture::Unlock()
{
    return mSurface->Unlock();
}
