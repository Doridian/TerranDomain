// DX7Rasterizer: the renderer (GERasterizer.h) on Direct3D 7.
#ifndef DX7_DX7RASTERIZER_H
#define DX7_DX7RASTERIZER_H

#include "DX7Api.h"
#include "DX7Vertex.h"

#include "../lle/GERasterizer.h"
#include "../lle/GETerrainMesh.h"

class DX7Screen;
class GEMaterial;

#define MAX_LIGHTS 8
// what the vertex buffer holds
#define VERTEX_BUFFER_SIZE 2442
// what no state is, so that setting one always sets the device's
#define NO_STATE 0xfffffff0
#define NO_MODE 4
#define NO_FILTER 3

class DX7_API DX7Rasterizer : public GERasterizer {
    // What a screen has. The name is ours, as are the names of its fields.
    struct Device {
        Device(DX7Screen *screen)
        {
            mScreen = screen;
            mDirect3D = NULL;
            mDevice = NULL;
            mVertexBuffer = NULL;
            mVertexCount = 0;
            mHasViewportChanged = true;
        }

        D3DVIEWPORT7 mViewport;
        IDirect3D7 *mDirect3D;
        IDirect3DDevice7 *mDevice;
        DX7Screen *mScreen;
        IDirect3DVertexBuffer7 *mVertexBuffer;
        U32 mVertexCount;           // in the buffer, already drawn
        U32 mStageCount;            // always 1; not read
        // what the device's texture stage is set to, as GETexture has it
        struct Stage {
            IDirectDrawSurface7 *mSurface;
            U32 mColorMode;
            U32 mAlphaMode;
            U32 mColorArgument1;    // Direct3D's
            U32 mColorArgument2;
            U32 mAlphaArgument1;
            U32 mAlphaArgument2;
            U32 mTextureAddressingMode;
            U32 mMinFilterMode;
            U32 mMagFilterMode;
            U32 mMipFilterMode;
            float mMipMapBias;
        } mStage;
        U32 mBlendingSource;
        U32 mBlendingDestination;
        U32 mIsZBufferOn;
        bool mIsIn3DMode;
        bool mHasViewportChanged;
        bool mIsZBufferWritten;
        bool mIsBlending;
        bool mCanModulateTextureAlpha;
        bool mSupportsDirtyRectangles;
    };

    ASSERT_SIZE(Device, 0x74);
    friend struct DeviceVectorInstances;                // ours, in the file of that name

public:
    DX7Rasterizer(const UString &name);
    virtual ~DX7Rasterizer();

    virtual S32 ActivateScreen(U32 screen, GETextureManager *manager, GEWindow *window, U32 backBufferCount,
                               bool hasZBuffer, U32 zBufferFormat);
    virtual S32 ActivateRenderingSurface(U32 screen, GETextureManager *manager, GEWindow *window, U32 width,
                                         U32 height);
    virtual S32 AddLight(GELight &light, U32 screen, U32 &index);
    virtual S32 AddValidScreen(GEScreen *screen);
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
                     GETexture *texture, U32 screen, bool orthographic);
    virtual S32 Draw3DLine(std::vector<std::pair<GE3DPoint, float> > &points, GETexture *texture, float position,
                           U32 screen, bool orthographic);
    virtual S32 DrawGridLines(GETerrainMesh &mesh, std::vector<GEGridLine<S32> > &lines,
                              GETexture *texture, float position, U32 screen, bool orthographic);
    virtual S32 DrawSky(GEModel *sky, U32 screen, float lodScale, bool orthographic);
    virtual S32 DrawTerrainGrid(GETerrainMesh &mesh, U32 screen, bool orthographic);
    virtual S32 DrawTerrainHighlight(GETerrainMesh &mesh, const U2DRectangle<S32> &area, U32 screen,
                                     bool orthographic, const GEColor &color, float opacity);
    virtual S32 DrawWater(GETerrainMesh &mesh, U32 screen, bool orthographic);
    virtual S32 EndScene(U32 screen);
    virtual S32 GetAvailableVideoMemory(U32 screen, U32 &bytes);
    virtual S32 GetTotalVideoMemory(U32 screen, U32 &bytes);
    virtual U32 GetCaps(U32 which, U32 screen);
    virtual bool GetCanModulateTextureAlpha(U32 screen);
    virtual bool GetDirtyRectangleSupport(U32 screen);
    virtual void Light(GETerrainMesh &mesh, U32 screen);
    virtual S32 RemoveAllLights(U32 screen);
    virtual S32 RemoveLight(U32 index, U32 screen);
    virtual void SetAlphaTesting(U32 state, U32 screen);
    virtual void SetAlphaTestingCompareState(U32 state, U32 screen);
    virtual void SetAlphaTestingRefValue(float value, U32 screen);
    virtual void SetAmbientColor(const GEColor &color, U32 screen);
    virtual void SetAmbientIntensity(float intensity, U32 screen);
    virtual void SetAntiAliasing(U32 state, U32 screen);
    virtual void SetBlending(U32 source, U32 destination, U32 screen);
    virtual void SetColorKeying(U32 state, U32 screen);
    virtual void SetCulling(U32 state);
    virtual void SetDebugColor(const GEColor &color);
    virtual void SetDisplayNoTextureMode(bool isOn, U32 screen);
    virtual void SetDisplayOverdrawMode(bool isOn, U32 screen);
    virtual void SetDithering(U32 state, U32 screen);
    virtual void SetDrawStyle(U32 style, U32 screen);
    virtual void SetFog(U32 state, U32 screen);
    virtual void SetFogColor(const GEColor &color, U32 screen);
    virtual void SetFogRange(float start, float end, U32 screen);
    virtual void SetFogType(U32 type, U32 screen);
    virtual void SetFogValue(float value, U32 screen);
    virtual void SetLighting(U32 state, U32 screen);
    virtual void SetShading(U32 shading, U32 screen);
    virtual void SetShadingColorSource(U32 source, U32 screen);
    virtual void SetSpecular(U32 state, U32 screen);
    virtual void SetTexture(GETexture *texture, U32 screen);
    virtual void SetViewport(const GEViewport &viewport, U32 screen);
    virtual void SetWaitForVSync(bool waitForVSync, U32 screen);
    virtual void SetZBuffer(U32 state, U32 screen);
    virtual void SetZCompare(U32 state, U32 screen);
    virtual S32 ShowScene(U32 screen);
    virtual void TransformToCamera(GETerrainMesh &mesh, GEViewport &viewport, float, bool, bool);
    virtual S32 UpdateLight(U32 index, GELight &light, U32 screen);

    S32 Draw(GELine *line, U32 screen) { return Draw(line, 1, screen); }
    S32 Draw(GEPoint *point, U32 screen) { return Draw(point, 1, screen); }

    // whether there is a device that draws by itself
    virtual bool GetIsScreenValid(DX7Screen *screen);

protected:
    virtual S32 ActivateRasterizer();
    virtual S32 ActivateTheScreen(U32 screen, GESurface *primary, GESurface *secondary, GETextureManager *manager,
                                  GEWindow *window);
    virtual S32 CreateTextureHandle(GETexture *) { return 0; }
    virtual S32 DemoteTexture(GETexture *) { return 0; }
    virtual void DestroyTextureHandle(GETexture *) {}
    virtual S32 DrawModelHierarchy(GEModel *model, U32 screen, float lodScale, bool orthographic);
    virtual S32 PromoteTexture(GETexture *) { return 0; }
    virtual void SetRenderTarget(GESurface *surface, U32 screen);

    virtual S32 CreateVertexBuffers(U32 screen);
    virtual S32 DrawTerrainMaterial(GEViewport *viewport, std::vector<GETerrainMesh::GETMPolygon *> &polygons,
                                    U32 screen);
    virtual S32 GetVideoMemory(U32 screen, U32 &total, U32 &available);

    static S32 sLights[MAX_LIGHTS];                 // which there are, for all screens alike

    void CopyStdColorVertices(GEModel *model, GEMaterial *material, D3DVERTEX_STD_COLOR *vertices);
    void CopyStdVertices(GEModel *model, GEMaterial *material, D3DVERTEX_STD_COLOR *vertices);
    void CopyAndSmoothStdColorVertices(GEModel *model, GEMaterial *material, D3DVERTEX_STD_COLOR *vertices);
    void CopyAndSmoothStdVertices(GEModel *model, GEMaterial *material, D3DVERTEX_STD_COLOR *vertices);
    float ComputePolyAreaOfCurrentVB(U32 screen);           // always 0
    void ConvertToD3DMatrix(const GETransformation &transform, D3DMATRIX &matrix);
    // room for so many vertices in the buffer; after its end it starts anew
    S32 LockVB(U32 count, U32 screen, D3DVERTEX_STD_COLOR *&vertices);
    S32 UnlockVB(U32 screen);
    S32 Set2DMode(U32 screen);                              // points are the view rectangle's pixels
    S32 Set3DMode(U32 screen);

    IDirect3DDevice7 *GetDevice(U32 screen) const { return mDevices[screen]->mDevice; }

    std::vector<Device *> mDevices;
    D3DCOLOR mDebugColor;
};

ASSERT_SIZE(DX7Rasterizer, 0x7c);

#endif
