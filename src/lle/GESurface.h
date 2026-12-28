// GESurface: a picture in the renderer's memory (lle's exports): the screen, a
// texture, a depth buffer. The renderer implements it; reading and writing
// picture files is the engine's (GESurface.cpp).
#ifndef LLE_GESURFACE_H
#define LLE_GESURFACE_H

#include "GEColor.h"
#include "GERectangle.h"
#include "UReferenceCounter.h"

struct HDC__;
class FSFileSpec;
class GEScreen;

// the layouts of a pixel, as dx7's table has them (dx7:10016754): alpha, red,
// green and blue from the highest bit. The names are ours
enum {
    kPixelFormatA8R8G8B8 = 0,
    kPixelFormatX8R8G8B8 = 1,
    kPixelFormatA4R4G4B4 = 2,
    kPixelFormatA1R5G5B5 = 3,
    kPixelFormatR5G5B5A1 = 4,
    kPixelFormatX1R5G5B5 = 5,
    kPixelFormatR5G5B5X1 = 6,
    kPixelFormatR5G6B5 = 7,
    kPixelFormatDXT1 = 8,
    kPixelFormatZ32 = 9,
    kPixelFormatZ24 = 10,
    kPixelFormatZ16 = 11,
    kPixelFormatShallowestZ = 12,       // the first there is of 16, 24 and 32 bits
    kPixelFormatDeepestZ = 13,          // the same from the other end
    kPixelFormatUnknown = 14
};

// what a surface is for (dx7:1000c6f1); the names are ours
enum {
    kSurfacePrimary = 0,                // the desktop's, in a window
    kSurfaceOffscreen = 1,              // to draw on
    kSurfacePrimaryFlipping = 2,        // the screen's, with back buffers attached
    kSurfaceDepth = 3,
    kSurfacePlain = 4,
    kSurfaceTexture = 5,
    kSurfaceMipMappedTexture = 6,       // its smaller levels are attached, one to the other
    kSurfaceBackBuffer = 7              // what CreateSurface makes the description of a flipping one's into
};

struct GESurfaceDescription {
    GESurfaceDescription() { mIgnoresAlpha = false; }

    U32 mType;
    U32 mPixelFormat;
    U32 mVolatility;                    // 0: may be written often
    U32 mWidth;
    U32 mHeight;
    U32 mBackBufferCount;
    U32 mMipLevelCount;
    U32 mPixelDepth;                    // in bits
    bool mIs3DRenderable;
    bool mIsTransparencyEnabled;        // one colour is see-through
    bool mIgnoresAlpha;                 // the file's, when it's read
};

ASSERT_SIZE(GESurfaceDescription, 0x24);

// the files a picture can come from; the names are ours
enum {
    kImageFileTGA = 0,
    kImageFileBMP = 1,                  // not written: always an error
    kImageFileJPG = 2,
    kImageFileJPG2 = 3                  // two in one: the colours, and the alpha as grey
};

class LLE_API GESurface : public UReferenceCounter {
public:
    virtual S32 AttachSurface(GESurface *surface) = 0;
    // VC6 lays overloads out last to first: the one with a rectangle is slot 2
    virtual S32 Clear(UNCHANGED GEColor &color, float opacity) = 0;
    virtual S32 Clear(UNCHANGED GERectangle &rectangle, UNCHANGED GEColor &color, float opacity) = 0;
    // from this one to the other
    virtual S32 CopyTo(GESurface *to, UNCHANGED GERectangle &from, UNCHANGED GERectangle &where, bool isTransparent) = 0;
    virtual S32 CopyWithFilter(GESurface *to, GERectangle &from, GERectangle &where) = 0;
    virtual S32 DetachSurface(U32 index) = 0;
    virtual S32 Flip(bool waitForVSync) = 0;
    virtual U32 GetAllocatedSize() = 0;             // with the attached ones
    virtual GESurface *GetAttachedSurface(U32 index) = 0;
    virtual U32 GetAttachedSurfaceCount() = 0;
    virtual U32 GetBytesPerRow() const = 0;         // while it's locked
    virtual U32 GetHeight() const = 0;
    virtual bool GetIs3DRenderable() const = 0;
    virtual bool GetIsTextLocked() const = 0;
    virtual bool GetIsTransparencyEnabled() const = 0;
    virtual unsigned char *GetMemoryAddress() const = 0;    // while it's locked
    virtual GEScreen *GetParentScreen() const = 0;
    virtual U32 GetPixelFormat() const = 0;
    virtual U32 GetPixelDepth() const = 0;
    virtual U32 GetSurfaceVolatility() const = 0;
    virtual const GESurfaceDescription &GetSurfaceDescription() const = 0;
    virtual HDC__ *GetTextDC() const = 0;           // while it's text locked: for GDI's text
    virtual const GEColor &GetTransparencyColor() const = 0;
    virtual U32 GetType() const = 0;
    virtual U32 GetWidth() const = 0;
    virtual S32 Lock() = 0;
    virtual S32 RestoreSurface() = 0;
    virtual void SetTransparencyColor(GEColor &color) = 0;
    virtual S32 TextLock() = 0;
    virtual S32 TextUnlock() = 0;
    virtual S32 Unlock() = 0;

    static S32 GetImageFileAttributes(FSFileSpec &file, unsigned char kind, U32 &width, U32 &height, U32 &depth);
    S32 Load(FSFileSpec &file, unsigned char kind);
    S32 Save(FSFileSpec &file, unsigned char kind);

protected:
    GESurface() {}
    virtual ~GESurface() {}

    static S32 GetBMPFileAttributes(FSFileSpec &file, U32 &width, U32 &height, U32 &depth);
    static S32 GetJPGFileAttributes(FSFileSpec &file, U32 &width, U32 &height, U32 &depth);
    static S32 GetJPG2FileAttributes(FSFileSpec &file, U32 &width, U32 &height, U32 &depth);
    static S32 GetTGAFileAttributes(FSFileSpec &file, U32 &width, U32 &height, U32 &depth);
    S32 LoadBMP(FSFileSpec &file);
    S32 LoadJPG(FSFileSpec &file);
    S32 LoadJPG2(FSFileSpec &file);
    S32 LoadTGA(FSFileSpec &file);
    S32 SaveAsBMP(FSFileSpec &file);
    S32 SaveAsJPG(FSFileSpec &file);
    S32 SaveAsJPG2(FSFileSpec &file);
    S32 SaveAsTGA(FSFileSpec &file);
};

ASSERT_SIZE(GESurface, 8);

#endif
