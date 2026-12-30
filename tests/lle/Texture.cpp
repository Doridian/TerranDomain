// Textures from their files, and once more after the screen's mode has changed.
// The screen's surfaces are ours: they write down what is copied where. So does
// what reads an image, GESurface::Load.
#include "../difftest/Difftest.h"
#include "../ee/Replace.h"

#include <stdio.h>
#include <string.h>

#define private public
#define protected public
#include "../../src/lle/FSMemoryFile.h"
#include "../../src/lle/FSPath.h"
#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GEScreen.h"
#include "../../src/lle/GESurface.h"
#include "../../src/lle/GETexture.h"
#include "../../src/lle/GETextureManager.h"

namespace {

template <class T>
struct Memory {                                 // zeros
    Memory() { Clear(); }
    void Clear() { memset(mBytes, 0, sizeof(mBytes)); }
    T *operator->() { return (T *)mBytes; }
    operator T *() { return (T *)mBytes; }

    void *mBytes[(sizeof(T) + sizeof(void *) - 1) / sizeof(void *)];
};

Test *sTest;
S32 sSurfaceCount;                              // those there are, and all there were
U32 sNextSurface;
bool sHasFailures;

void Put(const GESurfaceDescription &description)
{
    sTest->Put(&description, (char *)&description.mIs3DRenderable - (char *)&description);
    sTest->Put(description.mIs3DRenderable);
    sTest->Put(description.mIsTransparencyEnabled);
    sTest->Put(description.mIgnoresAlpha);
}
void Put(const GERectangle &rectangle)
{
    sTest->Put(rectangle.GetLeft());
    sTest->Put(rectangle.GetTop());
    sTest->Put(rectangle.GetRight());
    sTest->Put(rectangle.GetBottom());
}

class Surface : public GESurface {
public:
    Surface(const GESurfaceDescription &description) : mDescription(description)
    {
        mNumber = sNextSurface++;
        sSurfaceCount++;
        mNext = 0;
        if (description.mMipLevelCount > 1) {   // the next level
            GESurfaceDescription smaller = description;
            smaller.mWidth = description.mWidth > 1 ? description.mWidth / 2 : 1;
            smaller.mHeight = description.mHeight > 1 ? description.mHeight / 2 : 1;
            smaller.mMipLevelCount--;
            mNext = new Surface(smaller);
        }
    }
    virtual ~Surface()
    {
        sSurfaceCount--;
        if (mNext != 0)
            mNext->Dereference();
    }

    void Say(const char *what)
    {
        sTest->Put(what);
        sTest->Put(mNumber);
    }

    virtual S32 AttachSurface(GESurface *) { Say("AttachSurface"); return 0; }
    virtual S32 Clear(UNCHANGED GEColor &, float) { Say("Clear"); return 0; }
    virtual S32 Clear(UNCHANGED GERectangle &, UNCHANGED GEColor &, float) { Say("Clear"); return 0; }
    virtual S32 CopyTo(GESurface *to, UNCHANGED GERectangle &from, UNCHANGED GERectangle &where, bool isTransparent)
    {
        Say("CopyTo");
        ((Surface *)to)->Say("to");
        Put(from);
        Put(where);
        sTest->Put(isTransparent);
        return sHasFailures && sTest->OneIn(10) ? 5 : 0;
    }
    virtual S32 CopyWithFilter(GESurface *to, GERectangle &from, GERectangle &where)
    {
        Say("CopyWithFilter");
        ((Surface *)to)->Say("to");
        Put(from);
        Put(where);
        return 0;
    }
    virtual S32 DetachSurface(U32) { Say("DetachSurface"); return 0; }
    virtual S32 Flip(bool) { Say("Flip"); return 0; }
    virtual U32 GetAllocatedSize() { Say("GetAllocatedSize"); return 0; }
    virtual GESurface *GetAttachedSurface(U32 index)
    {
        Say("GetAttachedSurface");
        sTest->Put(index);
        return mNext;
    }
    virtual U32 GetAttachedSurfaceCount() { return mNext != 0; }
    virtual U32 GetBytesPerRow() const { return 0; }
    virtual U32 GetHeight() const { return mDescription.mHeight; }
    virtual bool GetIs3DRenderable() const { return mDescription.mIs3DRenderable; }
    virtual bool GetIsTextLocked() const { return false; }
    virtual bool GetIsTransparencyEnabled() const { return mDescription.mIsTransparencyEnabled; }
    virtual unsigned char *GetMemoryAddress() const { return 0; }
    virtual GEScreen *GetParentScreen() const { return (GEScreen *)0x5678; }
    virtual U32 GetPixelFormat() const { return mDescription.mPixelFormat; }
    virtual U32 GetPixelDepth() const { return mDescription.mPixelDepth; }
    virtual U32 GetSurfaceVolatility() const { return mDescription.mVolatility; }
    virtual const GESurfaceDescription &GetSurfaceDescription() const { return mDescription; }
    virtual HDC__ *GetTextDC() const { return 0; }
    virtual const GEColor &GetTransparencyColor() const { return mColor; }
    virtual U32 GetType() const { return mDescription.mType; }
    virtual U32 GetWidth() const { return mDescription.mWidth; }
    virtual S32 Lock() { Say("Lock"); return 0; }
    virtual S32 RestoreSurface() { Say("RestoreSurface"); return 0; }
    virtual void SetTransparencyColor(GEColor &) { Say("SetTransparencyColor"); }
    virtual S32 TextLock() { Say("TextLock"); return 0; }
    virtual S32 TextUnlock() { Say("TextUnlock"); return 0; }
    virtual S32 Unlock() { Say("Unlock"); return 0; }

    GESurfaceDescription mDescription;
    GEColor mColor;
    U32 mNumber;
    Surface *mNext;
};

class Screen : public GEScreen {
public:
    virtual S32 Capture(const GEWindow *, bool) { return 0; }
    virtual S32 CreateSurface(GESurfaceDescription &description, GESurface **surface)
    {
        sTest->Put("CreateSurface");
        gSystem.mFailingNew = 0;                // from here on there is enough
        Put(description);
        if (sHasFailures && sTest->OneIn(8))
            return 6;
        *surface = new Surface(description);
        return 0;
    }
    virtual S32 CreateAWindow(const GE2DPoint &, U32, U32, UNCHANGED UString &, UNCHANGED UString &, GEWindow *&, U32, GEWindow *)
    {
        return 0;
    }
    virtual bool Get32BitDeviceSupport() { return true; }
    virtual bool Get32BitTextureSupport() { return true; }
    virtual bool GetAttachedToDesktop() const { return true; }
    virtual bool GetCanMagFilterSurfaces() const { return true; }
    virtual bool GetCanMinFilterSurfaces() const { return true; }
    virtual const GEVideoMode &GetCurrentMode() const { return mMode; }
    virtual U32 GetCurrentModeIndex() const { return 0; }
    virtual const GERectangle &GetDesktopRectangle() { return mRectangle; }
    virtual bool GetIsFullScreen() const { return true; }
    virtual const GEVideoMode &GetMode(U32) const { return mMode; }
    virtual U32 GetModeCount() const { return 1; }
    virtual const UString &GetName() const { return mName; }
    virtual bool GetSharesPrimary() { return true; }
    virtual S32 Release(const GEWindow *) { return 0; }
    virtual S32 RestoreAllSurfaces() { return 0; }
    virtual S32 SetMode(U32) { return 0; }

    GEVideoMode mMode;
    GERectangle mRectangle;
    UString mName;
};

// The renderer: only told of textures' surfaces
struct Renderer {
    S32 NoteTexture(GETexture *texture)
    {
        sTest->Put("a texture's handle");
        sTest->Put(((Surface *)texture->mSurface)->mNumber);
        return 0;
    }

    void **mSlots;
};
void *sRendererSlots[100];

void Begin(Test &t)
{
    static Renderer renderer = { sRendererSlots };
    GERasterizer **active;
    GERasterizer **ofTextures;

    sTest = &t;
    sNextSurface = 0;
    sSurfaceCount = 0;
    for (U32 i = 0; i < sizeof(sRendererSlots) / sizeof(sRendererSlots[0]); i++)
        sRendererSlots[i] = MemberAddress(&Renderer::NoteTexture);
    t.Find("GERasterizer::sActiveRasterizer", active);
    t.Find("GETexture::sRasterizer", ofTextures);
    *active = (GERasterizer *)&renderer;
    *ofTextures = (GERasterizer *)&renderer;
}

// instead of GESurface::Load: an image has as many bytes as its first one says
S32 __fastcall LoadSurface(OF_THIS(Surface *surface), FSFileSpec &file, unsigned char kind)
{
    unsigned char bytes[4];
    U32 read = 0;

    surface->Say("Load");
    sTest->Put((U32)kind);
    file.Read(bytes, kind & 3, read);
    sTest->Put(read);
    sTest->Put(bytes, read);
    return sTest->OneIn(12) ? 7 : 0;
}

void PutTexture(GETexture *texture)
{
    sTest->Put(texture->GetReferenceCount());
    sTest->Put(&texture->mStage.mColorMode, BYTES_TO(&texture->mStage, mColorMode, mMipMapBias));
    sTest->Put(texture->mFrameTopLeftCorner.GetU());
    sTest->Put(texture->mFrameTopLeftCorner.GetV());
    sTest->Put((U32)(UPTR)texture->mScreen);
    sTest->Put(texture->mSurface == 0 ? -1 : (S32)((Surface *)texture->mSurface)->mNumber);
    sTest->Put(texture->mFrameTexture == texture);
    sTest->Put(texture->mFrames != 0);
    sTest->Put(texture->mFrameUVSize);
    sTest->Put(texture->mFrameFormat);
    sTest->Put(texture->mFrame);
    sTest->Put(texture->mFrameCount);
    sTest->Put(texture->mFramesPerRow);
    sTest->Put(texture->mMipLevelCount);
    sTest->Put(texture->mNumMipLevelsToDrop);
    sTest->Put(texture->mIsPromoted);
    sTest->Put(texture->mHasChanged);
    sTest->Put((U32)*(unsigned char *)&texture->mCreateMIPMaps);   // no constructor sets it
}

typedef void (GETexture::*TextureConstructor)(GETextureManager *);

DIFFTEST(LoadTexture, "GETexture::Load")
{
    S32 (GETexture::*load)(FSFileSpec &, GESurfaceDescription &, GEScreen *, bool, S32, U32);
    TextureConstructor construct;
    void (FSMemoryFile::*constructMemory)(U32, bool, U32);
    void (FSFileSpec::*constructFile)(const UString &);
    Memory<GETexture> texture;
    Screen screen;
    char path[MAX_PATH];
    U32 newsBefore;
    U32 i;
    bool isAfterFailure = true;                 // or it's the first

    Begin(t);
    t.Function(load);
    t.Find("??0GETexture@@AAE@PAVGETextureManager@@@Z", construct);
    t.Find("??0FSMemoryFile@@QAE@K_NK@Z", constructMemory);
    t.Find("??0FSFileSpec@@QAE@ABVUString@@@Z", constructFile);
    Replace(t, "GESurface::Load", (void *)LoadSurface);
    sprintf(path, "%sa.sst", t.EmptyDirectory());
    {
        // what the function's own file takes: nothing checks that
        Memory<FSMemoryFile> memory;
        gSystem.mFailingNew = 1000;
        (memory->*constructMemory)(1000, true, 1);
        newsBefore = 1000 - gSystem.mFailingNew;
        gSystem.mFailingNew = 0;
    }
    while (t.Case(1500)) {
        unsigned char data[400];
        U32 size = 0;
        U32 written;
        bool isInMemory = !t.OneIn(8);
        U32 format = t.OneIn(20) ? 2 : t.Random(0, 1);
        U32 width = 1 << t.Random(0, 4);
        U32 height = 1 << t.Random(0, 4);
        U32 frameCount = t.Random(1, t.OneIn(4) ? 18 : 4);
        U32 levelCount = t.OneIn(2) ? 1 : t.Random(0, 4);
        Memory<FSMemoryFile> memory;
        Memory<FSFileSpec> onDisk;
        FSFileSpec *file;
        GESurfaceDescription description;
        bool isOutOfMemory = isInMemory && t.OneIn(8);

        // with those of the case before that are still there
        bool isNew = t.OneIn(4) || isAfterFailure;
        isAfterFailure = isOutOfMemory;
        if (isOutOfMemory && t.IsNotForPort())
            continue;
        if (isNew) {
            sNextSurface = 0;
            sSurfaceCount = 0;
            texture.Clear();
            (texture->*construct)(0);
        }
        if (width * frameCount > 64 && !t.OneIn(4))
            frameCount = t.Random(1, 3);
        data[size++] = (unsigned char)t.Random(0, 1);
        data[size++] = (unsigned char)levelCount;
        *(U32 *)&data[2] = frameCount;
        *(U32 *)&data[6] = width;
        *(U32 *)&data[10] = height;
        for (size = 14; size < sizeof(data); size++)
            data[size] = (unsigned char)t.Random(0, 255);
        if (t.OneIn(10))
            size = t.Random(0, 40);
        if (isInMemory) {
            (memory->*constructMemory)(1000, true, 1);
            file = memory;
            file->Write(data, size, written);
            file->SetPosition(0, 0, false);
        } else {
            FILE *stream = fopen(path, "wb");
            fwrite(data, 1, size, stream);
            fclose(stream);
            (onDisk->*constructFile)(path);
            file = onDisk;
            if (!t.OneIn(5))
                file->Open(kfsaRead);
        }
        memset(&description, 0, sizeof(description));
        description.mPixelFormat = t.Random(0, 7);
        description.mPixelDepth = t.Random(1, 2) * 16;
        description.mVolatility = t.Random(0, 1);
        description.mType = 77;
        description.mBackBufferCount = 78;
        description.mMipLevelCount = 79;
        description.mIs3DRenderable = t.OneIn(2);
        // a file's textures don't get any other way: what isn't made would be used all the same
        sHasFailures = format == kFramesOnOneSurface && t.OneIn(2);
        if (isOutOfMemory)
            gSystem.mFailingNew = newsBefore + t.Random(1, 4);
        bool createMIPMaps = t.OneIn(2);
        S32 levelsToDrop = t.OneIn(2) ? 0 : t.Random(-1, 5);
        t.Put((texture->*load)(*file, description, &screen, createMIPMaps, levelsToDrop, format));
        gSystem.mFailingNew = 0;
        Put(description);
        PutTexture(texture);
        if (texture->mFrames != 0 && !isOutOfMemory)
            for (i = 1; i < texture->mFrameCount; i++)
                PutTexture(texture->mFrames[i]);
        t.Put(sSurfaceCount);
        file->~FSFileSpec();
        // it isn't fit for use any more: the next one would look for the images it hasn't
        if (isOutOfMemory || texture->mFrameFormat == kFramesAsTextures && texture->mFrames == 0) {
            texture.Clear();
            (texture->*construct)(0);
        }
    }
}

// --- all of a manager's

// a file that opens or not
class File : public FSFileSpec {
public:
    virtual ~File() { sTest->Put("deleted"); }
    virtual S32 Open(U32 access)
    {
        sTest->Put("Open");
        sTest->Put(access);
        return sTest->OneIn(5) ? 8 : 0;
    }
    virtual S32 Close()
    {
        sTest->Put("Close");
        return sTest->OneIn(5) ? 9 : 0;
    }
};

// instead of FSPath::FindFile
S32 __fastcall FindFile(OF_THIS(FSPath *path), const UString &name, FSFileSpec *&file)
{
    sTest->Put("FindFile");
    sTest->Put((U32)(UPTR)path);
    sTest->Put((const char *)name);
    if (sTest->OneIn(5))
        return 10;
    file = new File;
    return 0;
}
void ChangeStage(GETexture *texture)
{
    texture->mStage.mColorMode = sTest->Random(0, 3);
    texture->mStage.mAlphaMode = sTest->Random(0, 3);
    texture->mStage.mTextureAddressingMode = sTest->Random(0, 2);
    texture->mStage.mMinFilterMode = sTest->Random(0, 2);
    texture->mStage.mMagFilterMode = sTest->Random(0, 2);
    texture->mStage.mMipFilterMode = sTest->Random(0, 2);
    texture->mStage.mMipMapBias = sTest->Random(0, 3) * 0.25f;
    texture->mHasChanged = false;
}
// instead of GETexture::Load
S32 __fastcall LoadAgain(OF_THIS(GETexture *texture), FSFileSpec &, GESurfaceDescription &description, GEScreen *screen,
                         bool createMIPMaps, S32 mipLevelsToDrop, U32 frameFormat)
{
    sTest->Put("GETexture::Load");
    PutTexture(texture);
    sTest->Put(description.mPixelFormat);
    sTest->Put(description.mPixelDepth);
    sTest->Put(description.mVolatility);
    sTest->Put(description.mIs3DRenderable);
    sTest->Put(description.mIsTransparencyEnabled);
    sTest->Put(description.mIgnoresAlpha);
    sTest->Put((U32)(UPTR)screen);
    sTest->Put(createMIPMaps);
    sTest->Put(mipLevelsToDrop);
    sTest->Put(frameFormat);
    if (texture->mFrames != 0)
        for (U32 i = 0; i < texture->mFrameCount; i++) {
            sTest->Put(texture->mFrames[i]->GetReferenceCount());
            if (sTest->OneIn(2))
                ChangeStage(texture->mFrames[i]);
        }
    return sTest->OneIn(5) ? 11 : 0;
}
// instead of GETexture::Recreate
S32 __fastcall Recreate(OF_THIS(GETexture *texture), GEScreen *screen)
{
    sTest->Put("GETexture::Recreate");
    sTest->Put(((Surface *)texture->mSurface)->mNumber);
    sTest->Put((U32)(UPTR)screen);
    return sTest->Random(0, 3);
}

DIFFTEST(RefreshTextures, "GETextureManager::RefreshAllTextures")
{
    enum { kMostTextures = 4, kMostFrames = 5 };
    S32 (GETextureManager::*refresh)();
    void (GETextureManager::*constructManager)(FSPath *);
    TextureConstructor construct;
    static Memory<GETexture> textures[kMostTextures][kMostFrames];
    static GETexture *frames[kMostTextures][kMostFrames];
    U32 i;
    U32 j;

    Begin(t);
    t.Function(refresh);
    t.Find("??0GETextureManager@@QAE@PAVFSPath@@@Z", constructManager);
    t.Find("??0GETexture@@AAE@PAVGETextureManager@@@Z", construct);
    Replace(t, "?FindFile@FSPath@@QAEJABVUString@@AAPAVFSFileSpec@@@Z", (void *)FindFile);
    Replace(t, "GETexture::Load", (void *)LoadAgain);
    Replace(t, "GETexture::Recreate", (void *)Recreate);
    while (t.Case(500)) {
        Memory<GETextureManager> manager;
        U32 count = t.Random(0, kMostTextures);

        sHasFailures = false;
        (manager->*constructManager)(0);
        manager->mTexturePath = (FSPath *)0x4320;
        manager->mScreen = (GEScreen *)0x8765;
        for (i = 0; i < count; i++) {
            GETexture *texture = textures[i][0];
            GESurfaceDescription description;
            char name[8];

            for (j = 0; j < kMostFrames; j++) {
                textures[i][j].Clear();
                (textures[i][j]->*construct)(manager);
                ChangeStage(textures[i][j]);
                frames[i][j] = textures[i][j];
            }
            memset(&description, 0, sizeof(description));
            description.mPixelFormat = t.Random(0, 7);
            description.mPixelDepth = t.Random(1, 2) * 16;
            description.mVolatility = t.Random(0, 1);
            description.mIs3DRenderable = t.OneIn(2);
            description.mIsTransparencyEnabled = t.OneIn(2);
            texture->mSurface = new Surface(description);
            texture->mFrameCount = t.Random(0, kMostFrames);
            texture->mFrameFormat = t.OneIn(5) ? kFramesOnOneSurface : kFramesAsTextures;
            texture->mFrames = frames[i];
            texture->mCreateMIPMaps = t.OneIn(2);
            texture->mNumMipLevelsToDrop = t.Random(0, 3);
            sprintf(name, "%c%d", 'a' + t.Random(0, 25), i);
            manager->mTextures[UString(name)] = texture;
        }
        t.Put((manager->*refresh)());
        for (i = 0; i < count; i++) {
            for (j = 0; j < kMostFrames; j++)
                PutTexture(textures[i][j]);
            textures[i][0]->mSurface->Dereference();
        }
        t.Put(manager->mCriticalSection->mCount);
        t.Put((U32)manager->mTextures.size());
        t.Put(sSurfaceCount);
    }
}

}
