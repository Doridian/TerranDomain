// The monitor as the renderer sees it.
#ifndef TD_RENDER_SCREEN_H
#define TD_RENDER_SCREEN_H

#include "../../src/lle/GEScreen.h"

#include <vector>

class RenderScreen : public GEScreen {
public:
    RenderScreen();

    virtual S32 Capture(const GEWindow *window, bool isExclusive);
    virtual S32 CreateSurface(GESurfaceDescription &description, GESurface **surface);
    virtual S32 CreateAWindow(const GE2DPoint &position, U32 width, U32 height, UNCHANGED UString &className,
                              UNCHANGED UString &title, GEWindow *&window, U32 type, GEWindow *parent);
    virtual bool Get32BitDeviceSupport() { return true; }
    virtual bool Get32BitTextureSupport() { return true; }
    virtual bool GetAttachedToDesktop() const { return true; }
    virtual bool GetCanMagFilterSurfaces() const { return true; }
    virtual bool GetCanMinFilterSurfaces() const { return true; }
    virtual const GEVideoMode &GetCurrentMode() const { return mModes[mCurrentMode]; }
    virtual U32 GetCurrentModeIndex() const { return mCurrentMode; }
    virtual const GERectangle &GetDesktopRectangle();
    virtual bool GetIsFullScreen() const { return mIsFullScreen; }
    virtual const GEVideoMode &GetMode(U32 index) const { return mModes[index]; }
    virtual U32 GetModeCount() const { return (U32)mModes.size(); }
    virtual const UString &GetName() const { return mName; }
    virtual bool GetSharesPrimary() { return true; }
    virtual S32 Release(const GEWindow *window);
    virtual S32 RestoreAllSurfaces();
    virtual S32 SetMode(U32 index);

    virtual ~RenderScreen() {}

    // offers this size, too, in place of the last one given
    void SetOwnSize(U32 width, U32 height);

private:
    std::vector<GEVideoMode> mModes;
    U32 mCurrentMode;
    U32 mUsualModeCount;                        // without the own size's
    GERectangle mDesktopRectangle;
    UString mName;
    bool mIsFullScreen;
};

#endif
