// GESurface's picture files: written from a surface of the test's own, and read into one.
#include "../difftest/Difftest.h"
#include "../../src/lle/FSFileSpec.h"
#include "../../src/lle/GESurface.h"

#include <stdio.h>
#include <string.h>

enum { kLargest = 12, kMargin = 3 };

class Picture : public GESurface {
public:
    Picture(Test &t, U32 depth, U32 width, U32 height)
    {
        static const U32 kFormats16[] = { 2, 3, 4, 5, 6, 7 };

        mDepth = depth;
        mFormat = depth == 32 ? t.Random(0, 1) : kFormats16[t.Random(0, 5)];
        mWidth = width;
        mHeight = height;
        mPitch = (width + t.Random(0, kMargin)) * depth / 8;
        mLocks = 0;
        mLockFails = false;
        memset(&mDescription, 0, sizeof(mDescription));
        mDescription.mIgnoresAlpha = t.OneIn(3);
        for (U32 i = 0; i < sizeof(mPixels); i++)
            mPixels[i] = (unsigned char)t.Random();
    }
    virtual ~Picture() {}

    virtual S32 AttachSurface(GESurface *) { return 0; }
    virtual S32 Clear(UNCHANGED GEColor &, float) { return 0; }
    virtual S32 Clear(UNCHANGED GERectangle &, UNCHANGED GEColor &, float) { return 0; }
    virtual S32 CopyTo(GESurface *, UNCHANGED GERectangle &, UNCHANGED GERectangle &, bool) { return 0; }
    virtual S32 CopyWithFilter(GESurface *, GERectangle &, GERectangle &) { return 0; }
    virtual S32 DetachSurface(U32) { return 0; }
    virtual S32 Flip(bool) { return 0; }
    virtual U32 GetAllocatedSize() { return 0; }
    virtual GESurface *GetAttachedSurface(U32) { return 0; }
    virtual U32 GetAttachedSurfaceCount() { return 0; }
    virtual U32 GetBytesPerRow() const { return mPitch; }
    virtual U32 GetHeight() const { return mHeight; }
    virtual bool GetIs3DRenderable() const { return false; }
    virtual bool GetIsTextLocked() const { return false; }
    virtual bool GetIsTransparencyEnabled() const { return false; }
    virtual unsigned char *GetMemoryAddress() const { return (unsigned char *)mPixels; }
    virtual GEScreen *GetParentScreen() const { return 0; }
    virtual U32 GetPixelFormat() const { return mFormat; }
    virtual U32 GetPixelDepth() const { return mDepth; }
    virtual U32 GetSurfaceVolatility() const { return 0; }
    virtual const GESurfaceDescription &GetSurfaceDescription() const { return mDescription; }
    virtual HDC__ *GetTextDC() const { return 0; }
    virtual const GEColor &GetTransparencyColor() const { return mColor; }
    virtual U32 GetType() const { return 0; }
    virtual U32 GetWidth() const { return mWidth; }
    virtual S32 Lock()
    {
        mLocks = mLocks * 4 + 1;
        return mLockFails ? 8 : 0;
    }
    virtual S32 RestoreSurface() { return 0; }
    virtual void SetTransparencyColor(GEColor &) {}
    virtual S32 TextLock() { return 0; }
    virtual S32 TextUnlock() { return 0; }
    virtual S32 Unlock()
    {
        mLocks = mLocks * 4 + 2;
        return 0;
    }

    void PutAll(Test &t)
    {
        t.Put(mLocks);
        t.Put(mPixels, sizeof(mPixels));
    }

    U32 mDepth;
    U32 mFormat;
    U32 mWidth;
    U32 mHeight;
    U32 mPitch;
    U32 mLocks;
    bool mLockFails;
    GEColor mColor;
    GESurfaceDescription mDescription;
    unsigned char mPixels[(kLargest + kMargin) * kLargest * 4];
};

typedef S32 (GESurface::*FileFunction)(FSFileSpec &);

static void PutBytes(Test &t, const char *path)
{
    unsigned char data[8192];
    FILE *file = fopen(path, "rb");

    t.Put(file != 0);
    if (file != 0) {
        U32 size = fread(data, 1, sizeof(data), file);
        t.Put(size);
        t.Put(data, size);
        fclose(file);
    }
}

// On a file that's open already, with something in it, or not; that can't be made; that's open to
// be read.
static void RunSave(Test &t, bool mayLockFail)
{
    FileFunction save;

    t.Function(save);
    while (t.Case(200)) {
        char path[MAX_PATH];
        U32 depth = t.OneIn(2) ? 32 : 16;
        U32 width = t.Random(1, kLargest);
        U32 height = t.Random(1, kLargest);
        Picture picture(t, depth, width, height);
        S32 before = t.Random(0, 3);
        U32 written;

        picture.mLockFails = mayLockFail && t.OneIn(8);
        sprintf(path, t.OneIn(10) ? "%snowhere\\picture" : "%spicture", t.EmptyDirectory());
        UString name(path);
        FSFileSpec file(name);
        // Open wants a file that is there
        if (!t.OneIn(10)) {
            FILE *stream = fopen(path, "wb");
            if (stream != 0)
                fclose(stream);
        }
        if (before == 0) {
            file.Open(2);
            file.Write("before it", t.Random(0, 9), written);
        } else if (before == 1 && t.OneIn(2)) {
            file.Open(1);
        }
        t.Put((picture.*save)(file));
        t.Put(file.GetIsOpen());
        if (file.GetIsOpen()) {
            S32 position = -1;
            t.Put(file.GetPosition(position));
            t.Put(position);
            file.Close();
        }
        picture.PutAll(t);
        PutBytes(t, path);
    }
    t.EmptyDirectory();
}

DIFFTEST(SaveAsBMP, "GESurface::SaveAsBMP") { RunSave(t, true); }
// libjpeg ends the program if a picture has no lines (docs/BUGS.md)
DIFFTEST(SaveAsJPG2, "GESurface::SaveAsJPG2") { RunSave(t, false); }

// What the original writes, after a few bytes that aren't the picture's.
DIFFTEST(LoadJPG2, "GESurface::LoadJPG2")
{
    FileFunction load;
    union {
        void *mAddress;
        FileFunction mFunction;
    } save;

    t.Function(load);
    memset(&save, 0, sizeof(save));                 // elsewhere it's more than the address
    save.mAddress = Original("GESurface::SaveAsJPG2");
    while (t.Case(200)) {
        char path[MAX_PATH];
        U32 width = t.Random(1, kLargest);
        U32 height = t.Random(1, kLargest);
        Picture from(t, 32, width, height);
        Picture to(t, t.OneIn(2) ? 32 : 16, width, height);

        to.mLockFails = t.OneIn(8);
        sprintf(path, "%spicture", t.EmptyDirectory());
        UString name(path);
        FSFileSpec file(name);
        t.Put((from.*save.mFunction)(file));
        if (t.OneIn(8))
            file.Delete();
        else if (t.OneIn(3))
            file.Open(1);
        t.Put((to.*load)(file));
        t.Put(file.GetIsOpen());
        if (file.GetIsOpen()) {
            S32 position = -1;
            t.Put(file.GetPosition(position));
            t.Put(position);
            file.Close();
        }
        to.PutAll(t);
    }
    t.EmptyDirectory();
}

DIFFTEST(LoadTGA, "GESurface::LoadTGA")
{
    FileFunction load;

    t.Function(load);
    while (t.Case(400)) {
        char path[MAX_PATH];
        unsigned char header[18];
        unsigned char bytes[kLargest * kLargest * 4 + 300];
        U32 width = t.Random(1, kLargest);
        U32 height = t.Random(1, kLargest);
        U32 depth = t.OneIn(2) ? 32 : 24;
        U32 size = width * height * depth / 8;
        Picture to(t, t.OneIn(2) ? 32 : 16, width, height);
        U32 i;

        to.mLockFails = t.OneIn(8);
        memset(header, 0, sizeof(header));
        header[0] = (unsigned char)(t.OneIn(2) ? 0 : t.Random(0, 255));
        header[2] = 2;
        header[12] = (unsigned char)width;
        header[14] = (unsigned char)height;
        header[16] = (unsigned char)depth;
        header[17] = (unsigned char)t.Random();
        for (i = 0; i < sizeof(bytes); i++)
            bytes[i] = (unsigned char)t.Random();
        sprintf(path, "%spicture", t.EmptyDirectory());
        if (!t.OneIn(10)) {
            FILE *stream = fopen(path, "wb");
            if (t.OneIn(10)) {
                fwrite(header, 1, t.Random(0, 17), stream);
            } else {
                fwrite(header, 1, sizeof(header), stream);
                fwrite(bytes, 1, header[0] + size - (t.OneIn(10) ? 1 : 0), stream);
            }
            fclose(stream);
        }
        UString name(path);
        FSFileSpec file(name);
        if (t.OneIn(3))
            file.Open(t.OneIn(4) ? 2 : 1);
        t.Put((to.*load)(file));
        t.Put(file.GetIsOpen());
        if (file.GetIsOpen()) {
            S32 position = -1;
            t.Put(file.GetPosition(position));
            t.Put(position);
            file.Close();
        }
        to.PutAll(t);
    }
    t.EmptyDirectory();
}
