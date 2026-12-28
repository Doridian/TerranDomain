// DX7Surface: a DirectDraw surface.
#ifndef DX7_DX7SURFACE_H
#define DX7_DX7SURFACE_H

#include "DX7Api.h"
#include "Direct3D7.h"

#include "../lle/GESurface.h"

#include <vector>

class DX7_API DX7Surface : public GESurface {
    friend class DX7Screen;             // makes them

public:
    virtual S32 AttachSurface(GESurface *surface);
    virtual S32 Clear(UNCHANGED GERectangle &rectangle, UNCHANGED GEColor &color, float opacity);
    virtual S32 Clear(UNCHANGED GEColor &color, float opacity);
    virtual S32 CopyTo(GESurface *to, UNCHANGED GERectangle &from, UNCHANGED GERectangle &where, bool isTransparent);
    virtual S32 CopyWithFilter(GESurface *to, GERectangle &from, GERectangle &where);
    virtual S32 DetachSurface(U32 index);
    virtual S32 Flip(bool waitForVSync);
    virtual U32 GetAllocatedSize();
    virtual GESurface *GetAttachedSurface(U32 index) { return mAttachedSurfaces[index]; }
    virtual U32 GetAttachedSurfaceCount() { return mAttachedSurfaces.size(); }
    virtual U32 GetBytesPerRow() const { return mBytesPerRow; }
    virtual U32 GetHeight() const { return mDescription.mHeight; }
    virtual bool GetIs3DRenderable() const { return mDescription.mIs3DRenderable; }
    virtual bool GetIsTextLocked() const { return mIsTextLocked; }
    virtual bool GetIsTransparencyEnabled() const { return mDescription.mIsTransparencyEnabled; }
    virtual unsigned char *GetMemoryAddress() const { return mMemory; }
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
    virtual void SetTransparencyColor(GEColor &color);
    virtual S32 TextLock();
    virtual S32 TextUnlock();
    virtual S32 Unlock();

    operator IDirectDrawSurface7 *() { return mSurface; }

protected:
    virtual ~DX7Surface();

private:
    DX7Surface(IDirectDrawSurface7 *surface, const GESurfaceDescription &description, GEScreen *screen);

    // the four nearest pixels, by hand
    S32 Copy16BitWithFilter(DX7Surface *to, GERectangle &from, GERectangle &where);
    S32 Copy32BitWithFilter(DX7Surface *to, GERectangle &from, GERectangle &where);

    GESurfaceDescription mDescription;
    std::vector<GESurface *> mAttachedSurfaces;
    GEColor mTransparencyColor;
    IDirectDrawSurface7 *mSurface;
    GEScreen *mScreen;
    unsigned char *mMemory;
    HDC__ *mTextDC;
    U32 mBytesPerRow;
    bool mIsLocked;
    bool mIsTextLocked;
};

ASSERT_SIZE(DX7Surface, 0x60);

#endif
