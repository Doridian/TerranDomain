#include "GETexture.h"

#include "FSMemoryFile.h"
#include "GERasterizer.h"
#include "GETextureManager.h"
#include "UFloat.h"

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

GETexture::GETexture(GETextureManager *manager)
{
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

S32 GETexture::Lock(unsigned char *&memory, U32 &bytesPerRow)
{
    S32 result = mSurface->Lock();
    if (result == keseOK) {
        memory = mSurface->GetMemoryAddress();
        bytesPerRow = mSurface->GetBytesPerRow();
    }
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
        if (file.GetFileAccess() != kFSWrite)
            return kErrorIncomplete;
    } else {
        result = file.Open(kFSWrite);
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
        float position = (float)frame / (float)mFramesPerRow;
        float row = (float)(U32)position;
        mFrameTopLeftCorner.SetU(position - row);
        mFrameTopLeftCorner.SetV(row / (float)mFramesPerRow);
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
