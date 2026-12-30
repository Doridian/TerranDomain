// A picture in memory. What draws has its own copy of one and makes it again when GetChanges() is another number.
#ifndef TD_RENDER_SURFACE_H
#define TD_RENDER_SURFACE_H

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
    U32 GetPixel(U32 x, U32 y) const;           // as it's in memory

protected:
    virtual ~RenderSurface();

private:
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
};

#endif
