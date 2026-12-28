// DX7Screen: a monitor, with the DirectDraw of its graphics card.
#ifndef DX7_DX7SCREEN_H
#define DX7_DX7SCREEN_H

#include "DX7Api.h"
#include "Direct3D7.h"

#include "../lle/GEScreen.h"

#include <vector>

class DX7_API DX7Screen : public GEScreen {
    friend class DX7Rasterizer;
    // these find and make them (DX7Rasterizer.cpp)
    friend BOOL CALLBACK AddFoundScreen(GUID *guid, char *description, char *name, void *parameter);
    friend BOOL CALLBACK AddFoundScreenOfMonitor(GUID *guid, char *description, char *name, void *parameter,
                                                 HMONITOR__ *monitor);

public:
    virtual S32 Capture(const GEWindow *window, bool isExclusive);
    virtual S32 CreateSurface(GESurfaceDescription &description, GESurface **surface);
    virtual S32 CreateAWindow(const GE2DPoint &position, U32 width, U32 height, UNCHANGED UString &className,
                              UNCHANGED UString &title, GEWindow *&window, U32 type, GEWindow *parent);
    virtual bool Get32BitDeviceSupport() { return mSupports32BitDevice; }
    virtual bool Get32BitTextureSupport() { return mSupports32BitTexture; }
    virtual bool GetAttachedToDesktop() const { return mIsAttachedToDesktop; }
    virtual bool GetCanMagFilterSurfaces() const { return mCanMagFilterSurfaces; }
    virtual bool GetCanMinFilterSurfaces() const { return mCanMinFilterSurfaces; }
    virtual const GEVideoMode &GetCurrentMode() const { return mModes[mCurrentMode]; }
    virtual U32 GetCurrentModeIndex() const { return mCurrentMode; }
    virtual const GERectangle &GetDesktopRectangle();
    virtual bool GetIsFullScreen() const { return mIsFullScreen; }
    virtual const GEVideoMode &GetMode(U32 index) const { return mModes[index]; }
    virtual U32 GetModeCount() const { return mModes.size(); }
    virtual const UString &GetName() const { return *mName; }
    virtual bool GetSharesPrimary() { return mSharesPrimary; }
    virtual S32 Release(const GEWindow *window);
    virtual S32 RestoreAllSurfaces();
    virtual S32 SetMode(U32 index);

    operator IDirectDraw7 *() { return mDirectDraw; }
    static DX7Screen *GetScreen(U32 index) { return sScreens[index]; }
    static U32 GetScreenCount() { return sScreens.size(); }

private:
    DX7Screen(HMONITOR__ *monitor, IDirectDraw7 *directDraw, const UString &name, bool isAttachedToDesktop,
              bool sharesPrimary);
    virtual ~DX7Screen();

    static HRESULT CALLBACK EnumTextureFormatCallback(DDPIXELFORMAT *format, void *isSupported);
    static BOOL CALLBACK EnumVideoModeCallback(DDSURFACEDESC2 *description, void *modes);
    // whether a device can draw in 32 bits, and has 32 bit textures with an alpha
    void Test32BitSupport();
    static LRESULT CALLBACK TestWindowProc(HWND__ *window, UINT message, WPARAM wParam, LPARAM lParam);

    std::vector<GEVideoMode> mModes;
    GERectangle mDesktopRectangle;
    UString *mName;
    IDirectDraw7 *mDirectDraw;
    HMONITOR__ *mMonitor;               // always 0
    U32 mCurrentMode;
    bool mIsAttachedToDesktop;
    bool mIsFullScreen;
    bool mSharesPrimary;
    bool mCanMagFilterSurfaces;
    bool mCanMinFilterSurfaces;
    bool mSupports32BitDevice;
    bool mSupports32BitTexture;

    static std::vector<DX7Screen *> sScreens;
    static U32 sScreensCaptured;
    static bool sFirstCaptureWasAttachedToDesktop;
};

ASSERT_SIZE(DX7Screen, 0x44);

#endif
