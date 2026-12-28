// GEScreen: a monitor as the renderer sees it: its modes, and what makes
// surfaces and windows (lle's exports). The renderer implements it.
#ifndef LLE_GESCREEN_H
#define LLE_GESCREEN_H

#include "GERectangle.h"
#include "UString.h"

struct HINSTANCE__;
struct GESurfaceDescription;
class FSFileSpec;
class GESurface;
class GETextureManager;
class GEWindow;

struct GEVideoMode {
    U32 mWidth;
    U32 mHeight;
    U32 mRefreshRate;
    U32 mPixelDepth;                // in bits
    U32 mPixelFormat;               // GESurface.h
};

ASSERT_SIZE(GEVideoMode, 0x14);

LLE_API S32 GEInitialize(FSFileSpec &directory, HINSTANCE__ *const instance);

class LLE_API GEScreen {
public:
    // takes the whole screen for a window, or shares it; one of them has to
    // come before the others
    virtual S32 Capture(const GEWindow *window, bool isExclusive) = 0;
    // what the description leaves open is filled in
    virtual S32 CreateSurface(GESurfaceDescription &description, GESurface **surface) = 0;
    virtual S32 CreateAWindow(const GE2DPoint &position, U32 width, U32 height, UNCHANGED UString &className, UNCHANGED UString &title,
                              GEWindow *&window, U32 type, GEWindow *parent) = 0;
    virtual bool Get32BitDeviceSupport() = 0;
    virtual bool Get32BitTextureSupport() = 0;
    virtual bool GetAttachedToDesktop() const = 0;
    virtual bool GetCanMagFilterSurfaces() const = 0;
    virtual bool GetCanMinFilterSurfaces() const = 0;
    virtual const GEVideoMode &GetCurrentMode() const = 0;
    virtual U32 GetCurrentModeIndex() const = 0;
    virtual const GERectangle &GetDesktopRectangle() = 0;
    virtual bool GetIsFullScreen() const = 0;
    virtual const GEVideoMode &GetMode(U32 index) const = 0;
    virtual U32 GetModeCount() const = 0;
    virtual const UString &GetName() const = 0;
    virtual bool GetSharesPrimary() = 0;
    virtual S32 Release(const GEWindow *window) = 0;
    virtual S32 RestoreAllSurfaces() = 0;
    virtual S32 SetMode(U32 index) = 0;

    U32 GetRasterizerIndex() const { return mRasterizerIndex; }
    GETextureManager *GetTextureManager() const { return mTextureManager; }
    void SetRasterizerIndex(U32 index) { mRasterizerIndex = index; }
    void SetTextureManager(GETextureManager *manager) { mTextureManager = manager; }

protected:
    GEScreen() {}
    virtual ~GEScreen() {}

    static HINSTANCE__ *GetInstance() { return sInstance; }
    static void SetInstance(HINSTANCE__ *instance) { sInstance = instance; }

private:
    friend LLE_API S32 GEInitialize(FSFileSpec &directory, HINSTANCE__ *const instance);

    GETextureManager *mTextureManager;
    U32 mRasterizerIndex;

    static HINSTANCE__ *sInstance;
};

ASSERT_SIZE(GEScreen, 0xc);

#endif
