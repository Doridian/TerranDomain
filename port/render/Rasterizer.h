// The renderer (GERasterizer.h): it keeps every state, makes the arrays, surfaces and windows that the engine asks
// for, and draws as src/dx7 does, with a device (Device.h). Without one it draws nothing.
#ifndef TD_RENDER_RASTERIZER_H
#define TD_RENDER_RASTERIZER_H

#include "../../src/lle/GERasterizer.h"
#include "../../src/lle/GELight.h"
#include "../../src/lle/GETerrainMesh.h"

#include "Device.h"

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
    virtual S32 Clear(const GEColor &color, const GERectangle &rectangle, U32 screen);
    virtual S32 ClearZBuffer(float depth, const GERectangle &rectangle, U32 screen);
    virtual GEMovie *CreateMovie(const FSFileSpec &file, U32 screen);
    virtual GEMovie *CreateMovie(const FSFileSpec &file, U32 screen, const GERectangle &rectangle, bool isLooping);
    virtual GEPolygonArray *CreatePolygonArray(U32 size);
    virtual GEVertexArray *CreateVertexArray(U32 type, U32 size);
    virtual S32 Deactivate();
    virtual S32 Draw(GEBitmap *bitmap, U32 screen);
    virtual S32 Draw(GELine *lines, U32 count, U32 screen);
    virtual S32 Draw(GEModel *model, U32 screen, float lodScale, bool orthographic);
    virtual S32 Draw(GEPoint *points, U32 count, U32 screen);
    virtual S32 Draw(GERhombus *rhombus, U32 screen);
    virtual S32 Draw(GEText *text, GESurface *surface);
    virtual S32 Draw(GEText *text, const GERectangle &clip, GESurface *surface);
    virtual S32 Draw(GETerrainMesh &mesh, U32 screen, bool orthographic);
    virtual S32 Draw(GEPolygonArray &polygons, U32 polygonCount, GEVertexArray &vertices, U32 vertexCount,
                     GETexture *texture, U32 screen, bool);
    virtual S32 Draw3DLine(std::vector<std::pair<GE3DPoint, float> > &points, GETexture *texture, float position,
                           U32 screen, bool orthographic);
    virtual S32 DrawGridLines(GETerrainMesh &mesh, std::vector<GEGridLine<S32> > &lines, GETexture *texture,
                              float position, U32 screen, bool orthographic);
    virtual S32 DrawSky(GEModel *sky, U32 screen, float lodScale, bool orthographic);
    virtual S32 DrawTerrainGrid(GETerrainMesh &mesh, U32 screen, bool orthographic);
    virtual S32 DrawTerrainHighlight(GETerrainMesh &mesh, const U2DRectangle<S32> &area, U32 screen, bool orthographic,
                                     const GEColor &color, float opacity);
    virtual S32 DrawWater(GETerrainMesh &mesh, U32 screen, bool orthographic);
    virtual S32 EndScene(U32 screen);
    virtual S32 GetAvailableVideoMemory(U32 screen, U32 &bytes);
    virtual S32 GetTotalVideoMemory(U32 screen, U32 &bytes);
    virtual U32 GetCaps(U32, U32) { return 0; }
    virtual bool GetCanModulateTextureAlpha(U32) { return true; }
    virtual bool GetDirtyRectangleSupport(U32) { return true; }
    virtual void Light(GETerrainMesh &mesh, U32 screen);
    virtual S32 RemoveAllLights(U32 screen);
    virtual S32 RemoveLight(U32 index, U32 screen);
    virtual void SetAlphaTestingCompareState(U32 state, U32 screen);
    virtual void SetDebugColor(const GEColor &) {}
    virtual void SetShadingColorSource(U32 source, U32 screen);
    virtual void SetTexture(GETexture *texture, U32 screen);
    virtual void SetViewport(const GEViewport &viewport, U32 screen);
    virtual S32 ShowScene(U32 screen);
    virtual void TransformToCamera(GETerrainMesh &mesh, GEViewport &viewport, float time, bool isUnchanged,
                                   bool orthographic);
    virtual S32 UpdateLight(U32 index, GELight &light, U32 screen);

protected:
    virtual S32 ActivateRasterizer();
    virtual S32 ActivateTheScreen(U32, GESurface *, GESurface *, GETextureManager *, GEWindow *) { return 0; }
    virtual S32 CreateTextureHandle(GETexture *) { return 0; }
    virtual S32 DemoteTexture(GETexture *) { return 0; }
    virtual void DestroyTextureHandle(GETexture *) {}
    virtual S32 DrawModelHierarchy(GEModel *model, U32 screen, float lodScale, bool orthographic);
    virtual S32 PromoteTexture(GETexture *) { return 0; }
    virtual void SetRenderTarget(GESurface *surface, U32 screen);

private:
    void Use(U32 screen, GETextureManager *manager, GEWindow *window, GESurface *primary, GESurface *secondary);

    // Direct3D's transformations stay as the last call left them, and some calls of the original leave their own
    // (docs/BUGS.md): so these are kept as src/dx7 does.
    void Set2DMode();
    void Set3DMode(U32 screen);
    void SetCameraSpace(U32 screen, bool orthographic);
    void SetMaterial(const GEColor &color, float opacity);
    void Submit(U32 screen, U32 kind, const RenderVertex *vertices, U32 vertexCount, const U16 *indices = NULL,
                U32 indexCount = 0);
    void DrawMaterial(std::vector<GETerrainMesh::GETMPolygon *> &polygons, U32 screen);

    // Shadows.cpp
    void OfferShadows();
    bool BeginShadows(const float *direction, float distance);
    void EndShadows();
    void UseShadows(bool isOn, float rest);

    RenderState mState;         // but for what GERasterizer::Screen has
    bool mIsIn3DMode;
    RenderMatrix mShadowLight;  // from the world to the shadows' picture
    bool mHasViewportChanged;
    float mWaterPhase;
    std::vector<RenderVertex> mVertices;
};

// Makes it known as the plug-in that the engine looks for.
void RenderRegister();

#endif
