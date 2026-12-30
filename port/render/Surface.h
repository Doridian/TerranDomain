// A picture in memory. What draws has its own copy of one and makes it again when GetChanges() is another number.
#ifndef TD_RENDER_SURFACE_H
#define TD_RENDER_SURFACE_H

#include "../../src/lle/GEPixelFormat.h"
#include "../../src/lle/GESurface.h"

#include <vector>

class RenderSurface : public GESurface {
public:
    RenderSurface(const GESurfaceDescription &description, GEScreen *screen);

    virtual S32 AttachSurface(GESurface *surface);
    virtual S32 Clear(UNCHANGED GEColor &color, float opacity);
    virtual S32 Clear(UNCHANGED GERectangle &rectangle, UNCHANGED GEColor &color, float opacity);
    virtual S32 CopyTo(GESurface *to, UNCHANGED GERectangle &from, UNCHANGED GERectangle &where, bool isTransparent);
    virtual S32 CopyWithFilter(GESurface *to, GERectangle &from, GERectangle &where);
    virtual S32 DetachSurface(U32 index);
    virtual S32 Flip(bool waitForVSync);
    virtual U32 GetAllocatedSize();
    virtual GESurface *GetAttachedSurface(U32 index) { return mAttachedSurfaces[index]; }
    virtual U32 GetAttachedSurfaceCount() { return (U32)mAttachedSurfaces.size(); }
    virtual U32 GetBytesPerRow() const { return mBytesPerRow; }
    virtual U32 GetHeight() const { return mDescription.mHeight; }
    virtual bool GetIs3DRenderable() const { return mDescription.mIs3DRenderable; }
    virtual bool GetIsTextLocked() const { return mTextDC != NULL; }
    virtual bool GetIsTransparencyEnabled() const { return mDescription.mIsTransparencyEnabled; }
    virtual unsigned char *GetMemoryAddress() const { return (unsigned char *)mPixels.data(); }
    virtual GEScreen *GetParentScreen() const { return mScreen; }
    virtual U32 GetPixelFormat() const { return mDescription.mPixelFormat; }
    virtual U32 GetPixelDepth() const { return mDescription.mPixelDepth; }
    virtual U32 GetSurfaceVolatility() const { return mDescription.mVolatility; }
    virtual const GESurfaceDescription &GetSurfaceDescription() const { return mDescription; }
    virtual HDC__ *GetTextDC() const { return mTextDC; }
    virtual const GEColor &GetTransparencyColor() const { return mTransparencyColor; }
    virtual U32 GetType() const { return mDescription.mType; }
    virtual U32 GetWidth() const { return mDescription.mWidth; }
    virtual S32 Lock();
    virtual S32 RestoreSurface();
    virtual void SetTransparencyColor(GEColor &color) { mTransparencyColor = color; }
    virtual S32 TextLock();
    virtual S32 TextUnlock();
    virtual S32 Unlock();

    U32 GetChanges() const { return mChanges; }
    static bool HasAlpha(U32 format)
    {
        return format == kPixelFormatA8R8G8B8 || (format >= kPixelFormatA4R4G4B4 && format <= kPixelFormatR5G5B5A1);
    }
    // The transparent colour, and the bits of a pixel that count: in a format without alpha, the rest can be anything.
    void GetKey(U32 format, U32 &key, U32 &mask) const
    {
        mask = GEPackColor(format, 255, 255, 255, HasAlpha(format) ? 255 : 0);
        key = GEPackColor(format, mTransparencyColor, 1.0f) & mask;
    }
    bool HasMemory() const { return !mPixels.empty(); }
    // The device has drawn on it: its memory is out of date until somebody asks for it.
    void SetDrawn() { mIsDrawn = true; }
    bool IsDrawn() const { return mIsDrawn; }
    // Triangles in pixels of this surface, by the device: with the texture's alpha, or, with isCopy, all but its
    // transparent color
    void DrawFlat(const struct RenderVertex *vertices, U32 count, RenderSurface *texture, bool isCopy);
    void SetWritten() { mIsWritten = true; }    // by text, while it's text locked
    void WriteCoverage(U32 left, U32 top, U32 width, U32 height, const unsigned char *coverage);    // white, as alpha
    // From the device: red, green, blue and one more byte, the top row first.
    void Store(const unsigned char *pixels);
    U32 GetPixel(U32 x, U32 y) const;           // as it's in memory

protected:
    virtual ~RenderSurface();

private:
    void Fetch();               // before anything looks at the memory
    void SetPixel(U32 x, U32 y, U32 pixel);
    void Fill(S32 left, S32 top, S32 right, S32 bottom, U32 pixel);

    GESurfaceDescription mDescription;
    std::vector<GESurface *> mAttachedSurfaces;
    std::vector<unsigned char> mPixels;
    GEColor mTransparencyColor;
    GEScreen *mScreen;
    HDC__ *mTextDC;
    U32 mBytesPerPixel;
    U32 mBytesPerRow;
    U32 mChanges;
    bool mIsDrawn;
    bool mIsWritten;
};

#endif
