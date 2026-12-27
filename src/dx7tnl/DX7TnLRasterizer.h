// DX7TnLRasterizer: the renderer (src/dx7/) on a card that moves and lights
// the vertices itself. "DX7HRTnLDisplay.dll" is dx7's sources, compiled with
// DX7_TNL, and this class.
#ifndef DX7TNL_DX7TNLRASTERIZER_H
#define DX7TNL_DX7TNLRASTERIZER_H

#include "../dx7/DX7Rasterizer.h"

class DX7_API DX7TnLRasterizer : public DX7Rasterizer {
public:
    DX7TnLRasterizer(const UString &name);
    virtual ~DX7TnLRasterizer();

    virtual bool GetIsScreenValid(DX7Screen *screen);

protected:
    virtual S32 ActivateTheScreen(U32 screen, GESurface *primary, GESurface *secondary, GETextureManager *manager,
                                  GEWindow *window);
    virtual S32 CreateVertexBuffers(U32 screen);
};

ASSERT_SIZE(DX7TnLRasterizer, 0x7c);

#endif
