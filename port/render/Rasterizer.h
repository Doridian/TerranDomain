// The renderer (GERasterizer.h) without a picture: it keeps every state, makes the arrays, surfaces and windows
// that the engine asks for, and draws nothing.
#ifndef TD_RENDER_RASTERIZER_H
#define TD_RENDER_RASTERIZER_H

#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GELight.h"

#include <vector>

class RenderRasterizer : public GERasterizer {
public:
    RenderRasterizer(const UString &name);
    virtual ~RenderRasterizer();

    virtual S32 ActivateScreen(U32 screen, GETextureManager *manager, GEWindow *window, U32 backBufferCount,
                               bool hasZBuffer, U32 zBufferFormat);
    virtual S32 ActivateRenderingSurface(U32 screen, GETextureManager *manager, GEWindow *window, U32 width,
                                         U32 height);
    virtual S32 AddLight(GELight &light, U32 screen, U32 &index);
    virtual S32 BeginScene(GESurface *surface, U32 screen);
    virtual bool CanDoCurrentState(GETexture *texture, U32 screen);
    virtual S32 Clear(const GEColor &, const GERectangle &, U32) { return 0; }
    virtual S32 ClearZBuffer(float, const GERectangle &, U32) { return 0; }
    virtual GEMovie *CreateMovie(const FSFileSpec &file, U32 screen);
    virtual GEMovie *CreateMovie(const FSFileSpec &file, U32 screen, const GERectangle &rectangle, bool isLooping);
    virtual GEPolygonArray *CreatePolygonArray(U32 size);
    virtual GEVertexArray *CreateVertexArray(U32 type, U32 size);
    virtual S32 Deactivate();
    virtual S32 Draw(GEBitmap *, U32) { return 0; }
    virtual S32 Draw(GELine *, U32, U32) { return 0; }
    virtual S32 Draw(GEModel *, U32, float, bool) { return 0; }
    virtual S32 Draw(GEPoint *, U32, U32) { return 0; }
    virtual S32 Draw(GERhombus *, U32) { return 0; }
    virtual S32 Draw(GEText *, GESurface *) { return 0; }
    virtual S32 Draw(GEText *, const GERectangle &, GESurface *) { return 0; }
    virtual S32 Draw(GETerrainMesh &, U32, bool) { return 0; }
    virtual S32 Draw(GEPolygonArray &, U32, GEVertexArray &, U32, GETexture *, U32, bool) { return 0; }
    virtual S32 Draw3DLine(std::vector<std::pair<GE3DPoint, float> > &, GETexture *, float, U32, bool) { return 0; }
    virtual S32 DrawGridLines(GETerrainMesh &, std::vector<GEGridLine<S32> > &, GETexture *, float, U32, bool) { return 0; }
    virtual S32 DrawSky(GEModel *, U32, float, bool) { return 0; }
    virtual S32 DrawTerrainGrid(GETerrainMesh &, U32, bool) { return 0; }
    virtual S32 DrawTerrainHighlight(GETerrainMesh &, const U2DRectangle<S32> &, U32, bool, const GEColor &, float) { return 0; }
    virtual S32 DrawWater(GETerrainMesh &, U32, bool) { return 0; }
    virtual S32 EndScene(U32) { return 0; }
    virtual S32 GetAvailableVideoMemory(U32 screen, U32 &bytes);
    virtual S32 GetTotalVideoMemory(U32 screen, U32 &bytes);
    virtual U32 GetCaps(U32, U32) { return 0; }
    virtual bool GetCanModulateTextureAlpha(U32) { return true; }
    virtual bool GetDirtyRectangleSupport(U32) { return true; }
    virtual void Light(GETerrainMesh &, U32) {}
    virtual S32 RemoveAllLights(U32 screen);
    virtual S32 RemoveLight(U32 index, U32 screen);
    virtual void SetDebugColor(const GEColor &) {}
    virtual void SetTexture(GETexture *texture, U32 screen);
    virtual S32 ShowScene(U32 screen);
    virtual void TransformToCamera(GETerrainMesh &, GEViewport &, float, bool, bool) {}
    virtual S32 UpdateLight(U32 index, GELight &light, U32 screen);

protected:
    virtual S32 ActivateRasterizer();
    virtual S32 ActivateTheScreen(U32, GESurface *, GESurface *, GETextureManager *, GEWindow *) { return 0; }
    virtual S32 CreateTextureHandle(GETexture *) { return 0; }
    virtual S32 DemoteTexture(GETexture *) { return 0; }
    virtual void DestroyTextureHandle(GETexture *) {}
    virtual S32 DrawModelHierarchy(GEModel *, U32, float, bool) { return 0; }
    virtual S32 PromoteTexture(GETexture *) { return 0; }
    virtual void SetRenderTarget(GESurface *surface, U32 screen);

private:
    enum { kMaxLights = 8 };

    void Use(U32 screen, GETextureManager *manager, GEWindow *window, GESurface *primary, GESurface *secondary);

    GELight mLights[kMaxLights];
    bool mIsLightUsed[kMaxLights];
};

// Makes it known as the plug-in that the engine looks for.
void RenderRegister();

#endif
