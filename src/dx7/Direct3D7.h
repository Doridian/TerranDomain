// DirectDraw 7 and Direct3D 7, as far as the renderer uses them: Microsoft's
// public interface, newer than VC6's own headers (version 5), which have the
// structures and constants that didn't change.
#ifndef DX7_DIRECT3D7_H
#define DX7_DIRECT3D7_H

#include <windows.h>
#include <ddraw.h>
#include <d3dtypes.h>
#include <d3dcaps.h>

#include "../common/StaticAssert.h"

struct HMONITOR__;
struct IDirect3D7;
struct IDirect3DDevice7;
struct IDirect3DVertexBuffer7;
struct IDirectDrawSurface7;

// DirectDraw 7

struct DDSCAPS2 {
    DWORD dwCaps;
    DWORD dwCaps2;
    DWORD dwCaps3;
    DWORD dwCaps4;
};

struct _DDSURFACEDESC2 {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwHeight;
    DWORD dwWidth;
    LONG lPitch;
    DWORD dwBackBufferCount;
    union {
        DWORD dwMipMapCount;
        DWORD dwRefreshRate;
    };
    DWORD dwAlphaBitDepth;
    DWORD dwReserved;
    void *lpSurface;
    DDCOLORKEY ddckCKDestOverlay;
    DDCOLORKEY ddckCKDestBlt;
    DDCOLORKEY ddckCKSrcOverlay;
    DDCOLORKEY ddckCKSrcBlt;
    DDPIXELFORMAT ddpfPixelFormat;
    DDSCAPS2 ddsCaps;
    DWORD dwTextureStage;
};
typedef _DDSURFACEDESC2 DDSURFACEDESC2;

ASSERT_SIZE(DDSURFACEDESC2, 0x7c);

struct DDCAPS7 {
    DWORD dwSize;
    DWORD dwCaps;
    DWORD dwCaps2;
    DWORD dwCKeyCaps;
    DWORD dwFXCaps;
    DWORD dwOthers[90];             // not used here
};

ASSERT_SIZE(DDCAPS7, 0x17c);

#define MAX_DDDEVICEID_STRING 512

struct DDDEVICEIDENTIFIER2 {
    char szDriver[MAX_DDDEVICEID_STRING];
    char szDescription[MAX_DDDEVICEID_STRING];
    LARGE_INTEGER liDriverVersion;
    DWORD dwVendorId;
    DWORD dwDeviceId;
    DWORD dwSubSysId;
    DWORD dwRevision;
    GUID guidDeviceIdentifier;
    DWORD dwWHQLLevel;
};

ASSERT_SIZE(DDDEVICEIDENTIFIER2, 0x430);

#define DDSCAPS2_HINTDYNAMIC 0x00000004
#define DDSCAPS2_HINTSTATIC 0x00000008
#define DDSCAPS2_TEXTUREMANAGE 0x00000010
#define DDSCL_MULTITHREADED 0x00000400
#define DDSCL_FPUSETUP 0x00000800
#define DDSCL_FPUPRESERVE 0x00001000
#define DDBLT_DONOTWAIT 0x08000000
#define D3D_OK DD_OK
#define DDFLIP_NOVSYNC 0x00000008
#define DDFLIP_DONOTWAIT 0x00000020
#define DDLOCK_DISCARDCONTENTS 0x00002000
#define DDLOCK_NOOVERWRITE 0x00001000

typedef BOOL(WINAPI *LPDDENUMMODESCALLBACK2)(_DDSURFACEDESC2 *, void *);  // HRESULT in the API

extern const GUID IID_IDirectDraw7;
extern const GUID IID_IDirect3D7;
extern const GUID IID_IDirect3DHALDevice;
extern const GUID IID_IDirect3DTnLHalDevice;

struct IDirectDraw7 : public IUnknown {
    virtual HRESULT WINAPI Compact() = 0;
    virtual HRESULT WINAPI CreateClipper(DWORD, IDirectDrawClipper **, IUnknown *) = 0;
    virtual HRESULT WINAPI CreatePalette(DWORD, PALETTEENTRY *, IDirectDrawPalette **, IUnknown *) = 0;
    virtual HRESULT WINAPI CreateSurface(DDSURFACEDESC2 *, IDirectDrawSurface7 **, IUnknown *) = 0;
    virtual HRESULT WINAPI DuplicateSurface(IDirectDrawSurface7 *, IDirectDrawSurface7 **) = 0;
    virtual HRESULT WINAPI EnumDisplayModes(DWORD, DDSURFACEDESC2 *, void *, LPDDENUMMODESCALLBACK2) = 0;
    virtual HRESULT WINAPI EnumSurfaces(DWORD, DDSURFACEDESC2 *, void *, void *) = 0;
    virtual HRESULT WINAPI FlipToGDISurface() = 0;
    virtual HRESULT WINAPI GetCaps(DDCAPS7 *, DDCAPS7 *) = 0;
    virtual HRESULT WINAPI GetDisplayMode(DDSURFACEDESC2 *) = 0;
    virtual HRESULT WINAPI GetFourCCCodes(DWORD *, DWORD *) = 0;
    virtual HRESULT WINAPI GetGDISurface(IDirectDrawSurface7 **) = 0;
    virtual HRESULT WINAPI GetMonitorFrequency(DWORD *) = 0;
    virtual HRESULT WINAPI GetScanLine(DWORD *) = 0;
    virtual HRESULT WINAPI GetVerticalBlankStatus(BOOL *) = 0;
    virtual HRESULT WINAPI Initialize(GUID *) = 0;
    virtual HRESULT WINAPI RestoreDisplayMode() = 0;
    virtual HRESULT WINAPI SetCooperativeLevel(HWND, DWORD) = 0;
    virtual HRESULT WINAPI SetDisplayMode(DWORD, DWORD, DWORD, DWORD, DWORD) = 0;
    virtual HRESULT WINAPI WaitForVerticalBlank(DWORD, HANDLE) = 0;
    virtual HRESULT WINAPI GetAvailableVidMem(DDSCAPS2 *, DWORD *, DWORD *) = 0;
    virtual HRESULT WINAPI GetSurfaceFromDC(HDC, IDirectDrawSurface7 **) = 0;
    virtual HRESULT WINAPI RestoreAllSurfaces() = 0;
    virtual HRESULT WINAPI TestCooperativeLevel() = 0;
    virtual HRESULT WINAPI GetDeviceIdentifier(DDDEVICEIDENTIFIER2 *, DWORD) = 0;
    virtual HRESULT WINAPI StartModeTest(SIZE *, DWORD, DWORD) = 0;
    virtual HRESULT WINAPI EvaluateMode(DWORD, DWORD *) = 0;
};

struct IDirectDrawSurface7 : public IUnknown {
    virtual HRESULT WINAPI AddAttachedSurface(IDirectDrawSurface7 *) = 0;
    virtual HRESULT WINAPI AddOverlayDirtyRect(RECT *) = 0;
    virtual HRESULT WINAPI Blt(RECT *, IDirectDrawSurface7 *, RECT *, DWORD, DDBLTFX *) = 0;
    virtual HRESULT WINAPI BltBatch(DDBLTBATCH *, DWORD, DWORD) = 0;
    virtual HRESULT WINAPI BltFast(DWORD, DWORD, IDirectDrawSurface7 *, RECT *, DWORD) = 0;
    virtual HRESULT WINAPI DeleteAttachedSurface(DWORD, IDirectDrawSurface7 *) = 0;
    virtual HRESULT WINAPI EnumAttachedSurfaces(void *, void *) = 0;
    virtual HRESULT WINAPI EnumOverlayZOrders(DWORD, void *, void *) = 0;
    virtual HRESULT WINAPI Flip(IDirectDrawSurface7 *, DWORD) = 0;
    virtual HRESULT WINAPI GetAttachedSurface(DDSCAPS2 *, IDirectDrawSurface7 **) = 0;
    virtual HRESULT WINAPI GetBltStatus(DWORD) = 0;
    virtual HRESULT WINAPI GetCaps(DDSCAPS2 *) = 0;
    virtual HRESULT WINAPI GetClipper(IDirectDrawClipper **) = 0;
    virtual HRESULT WINAPI GetColorKey(DWORD, DDCOLORKEY *) = 0;
    virtual HRESULT WINAPI GetDC(HDC *) = 0;
    virtual HRESULT WINAPI GetFlipStatus(DWORD) = 0;
    virtual HRESULT WINAPI GetOverlayPosition(LONG *, LONG *) = 0;
    virtual HRESULT WINAPI GetPalette(IDirectDrawPalette **) = 0;
    virtual HRESULT WINAPI GetPixelFormat(DDPIXELFORMAT *) = 0;
    virtual HRESULT WINAPI GetSurfaceDesc(DDSURFACEDESC2 *) = 0;
    virtual HRESULT WINAPI Initialize(IDirectDraw7 *, DDSURFACEDESC2 *) = 0;
    virtual HRESULT WINAPI IsLost() = 0;
    virtual HRESULT WINAPI Lock(RECT *, DDSURFACEDESC2 *, DWORD, HANDLE) = 0;
    virtual HRESULT WINAPI ReleaseDC(HDC) = 0;
    virtual HRESULT WINAPI Restore() = 0;
    virtual HRESULT WINAPI SetClipper(IDirectDrawClipper *) = 0;
    virtual HRESULT WINAPI SetColorKey(DWORD, DDCOLORKEY *) = 0;
    virtual HRESULT WINAPI SetOverlayPosition(LONG, LONG) = 0;
    virtual HRESULT WINAPI SetPalette(IDirectDrawPalette *) = 0;
    virtual HRESULT WINAPI Unlock(RECT *) = 0;
    // more that isn't used
};

// Direct3D 7

struct D3DVIEWPORT7 {
    DWORD dwX;
    DWORD dwY;
    DWORD dwWidth;
    DWORD dwHeight;
    float dvMinZ;
    float dvMaxZ;
};

struct D3DMATERIAL7 {
    D3DCOLORVALUE dcvDiffuse;
    D3DCOLORVALUE dcvAmbient;
    D3DCOLORVALUE dcvSpecular;
    D3DCOLORVALUE dcvEmissive;
    float dvPower;
};

ASSERT_SIZE(D3DMATERIAL7, 0x44);

struct D3DLIGHT7 {
    D3DLIGHTTYPE dltType;
    D3DCOLORVALUE dcvDiffuse;
    D3DCOLORVALUE dcvSpecular;
    D3DCOLORVALUE dcvAmbient;
    D3DVECTOR dvPosition;
    D3DVECTOR dvDirection;
    float dvRange;
    float dvFalloff;
    float dvAttenuation0;
    float dvAttenuation1;
    float dvAttenuation2;
    float dvTheta;
    float dvPhi;
};

ASSERT_SIZE(D3DLIGHT7, 0x68);

struct D3DVERTEXBUFFERDESC {
    DWORD dwSize;
    DWORD dwCaps;
    DWORD dwFVF;
    DWORD dwNumVertices;
};

struct D3DDEVICEDESC7 {
    DWORD dwDevCaps;
    D3DPRIMCAPS dpcLineCaps;
    D3DPRIMCAPS dpcTriCaps;
    DWORD dwDeviceRenderBitDepth;
    DWORD dwDeviceZBufferBitDepth;
    DWORD dwMinTextureWidth;
    DWORD dwMinTextureHeight;
    DWORD dwMaxTextureWidth;
    DWORD dwMaxTextureHeight;
    DWORD dwMaxTextureRepeat;
    DWORD dwMaxTextureAspectRatio;
    DWORD dwMaxAnisotropy;
    float dvGuardBandLeft;
    float dvGuardBandTop;
    float dvGuardBandRight;
    float dvGuardBandBottom;
    float dvExtentsAdjust;
    DWORD dwStencilCaps;
    DWORD dwFVFCaps;
    DWORD dwTextureOpCaps;
    WORD wMaxTextureBlendStages;
    WORD wMaxSimultaneousTextures;
    DWORD dwMaxActiveLights;
    float dvMaxVertexW;
    GUID deviceGUID;
    WORD wMaxUserClipPlanes;
    WORD wMaxVertexBlendMatrices;
    DWORD dwVertexProcessingCaps;
    DWORD dwReserved1;
    DWORD dwReserved2;
    DWORD dwReserved3;
    DWORD dwReserved4;
};

ASSERT_SIZE(D3DDEVICEDESC7, 0xec);

#define D3DDEVCAPS_HWTRANSFORMANDLIGHT 0x00010000
#define D3DDEVCAPS_HWRASTERIZATION 0x00080000

#define D3DFVF_XYZ 0x002
#define D3DFVF_XYZRHW 0x004
#define D3DFVF_NORMAL 0x010
#define D3DFVF_DIFFUSE 0x040
#define D3DFVF_TEX1 0x100

#define D3DVBCAPS_SYSTEMMEMORY 0x00000800
#define D3DVBCAPS_WRITEONLY 0x00010000

// new render states; the others are in D3DRENDERSTATETYPE
#define D3DRENDERSTATE_CLIPPING ((D3DRENDERSTATETYPE)136)
#define D3DRENDERSTATE_LIGHTING ((D3DRENDERSTATETYPE)137)
#define D3DRENDERSTATE_EXTENTS ((D3DRENDERSTATETYPE)138)
#define D3DRENDERSTATE_AMBIENT ((D3DRENDERSTATETYPE)139)
#define D3DRENDERSTATE_FOGVERTEXMODE ((D3DRENDERSTATETYPE)140)
#define D3DRENDERSTATE_COLORVERTEX ((D3DRENDERSTATETYPE)141)
#define D3DRENDERSTATE_LOCALVIEWER ((D3DRENDERSTATETYPE)142)
#define D3DRENDERSTATE_NORMALIZENORMALS ((D3DRENDERSTATETYPE)143)
#define D3DRENDERSTATE_DIFFUSEMATERIALSOURCE ((D3DRENDERSTATETYPE)145)
#define D3DRENDERSTATE_SPECULARMATERIALSOURCE ((D3DRENDERSTATETYPE)146)
#define D3DRENDERSTATE_AMBIENTMATERIALSOURCE ((D3DRENDERSTATETYPE)147)
#define D3DRENDERSTATE_EMISSIVEMATERIALSOURCE ((D3DRENDERSTATETYPE)148)

enum D3DTEXTURESTAGESTATETYPE {
    D3DTSS_COLOROP = 1,
    D3DTSS_COLORARG1 = 2,
    D3DTSS_COLORARG2 = 3,
    D3DTSS_ALPHAOP = 4,
    D3DTSS_ALPHAARG1 = 5,
    D3DTSS_ALPHAARG2 = 6,
    D3DTSS_TEXCOORDINDEX = 11,
    D3DTSS_ADDRESS = 12,
    D3DTSS_MAGFILTER = 16,
    D3DTSS_MINFILTER = 17,
    D3DTSS_MIPFILTER = 18,
    D3DTSS_MIPMAPLODBIAS = 19
};

enum { D3DTOP_DISABLE = 1, D3DTOP_SELECTARG1 = 2, D3DTOP_SELECTARG2 = 3, D3DTOP_MODULATE = 4 };
enum { D3DTA_DIFFUSE = 0, D3DTA_CURRENT = 1, D3DTA_TEXTURE = 2 };
enum { D3DTFN_POINT = 1, D3DTFN_LINEAR = 2, D3DTFN_ANISOTROPIC = 3 };
enum { D3DTFG_POINT = 1, D3DTFG_LINEAR = 2, D3DTFG_FLATCUBIC = 3 };
enum { D3DTFP_NONE = 1, D3DTFP_POINT = 2, D3DTFP_LINEAR = 3 };
enum { D3DMCS_MATERIAL = 0, D3DMCS_COLOR1 = 1 };

typedef HRESULT(WINAPI *LPD3DENUMDEVICESCALLBACK7)(char *, char *, D3DDEVICEDESC7 *, void *);
typedef HRESULT(WINAPI *LPD3DENUMPIXELFORMATSCALLBACK)(DDPIXELFORMAT *, void *);

struct IDirect3D7 : public IUnknown {
    virtual HRESULT WINAPI EnumDevices(LPD3DENUMDEVICESCALLBACK7, void *) = 0;
    virtual HRESULT WINAPI CreateDevice(const GUID &, IDirectDrawSurface7 *, IDirect3DDevice7 **) = 0;
    virtual HRESULT WINAPI CreateVertexBuffer(D3DVERTEXBUFFERDESC *, IDirect3DVertexBuffer7 **, DWORD) = 0;
    virtual HRESULT WINAPI EnumZBufferFormats(const GUID &, LPD3DENUMPIXELFORMATSCALLBACK, void *) = 0;
    virtual HRESULT WINAPI EvictManagedTextures() = 0;
};

struct IDirect3DDevice7 : public IUnknown {
    virtual HRESULT WINAPI GetCaps(D3DDEVICEDESC7 *) = 0;
    virtual HRESULT WINAPI EnumTextureFormats(LPD3DENUMPIXELFORMATSCALLBACK, void *) = 0;
    virtual HRESULT WINAPI BeginScene() = 0;
    virtual HRESULT WINAPI EndScene() = 0;
    virtual HRESULT WINAPI GetDirect3D(IDirect3D7 **) = 0;
    virtual HRESULT WINAPI SetRenderTarget(IDirectDrawSurface7 *, DWORD) = 0;
    virtual HRESULT WINAPI GetRenderTarget(IDirectDrawSurface7 **) = 0;
    virtual HRESULT WINAPI Clear(DWORD, D3DRECT *, DWORD, D3DCOLOR, float, DWORD) = 0;
    virtual HRESULT WINAPI SetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX *) = 0;
    virtual HRESULT WINAPI GetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX *) = 0;
    virtual HRESULT WINAPI SetViewport(D3DVIEWPORT7 *) = 0;
    virtual HRESULT WINAPI MultiplyTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX *) = 0;
    virtual HRESULT WINAPI GetViewport(D3DVIEWPORT7 *) = 0;
    virtual HRESULT WINAPI SetMaterial(D3DMATERIAL7 *) = 0;
    virtual HRESULT WINAPI GetMaterial(D3DMATERIAL7 *) = 0;
    virtual HRESULT WINAPI SetLight(DWORD, D3DLIGHT7 *) = 0;
    virtual HRESULT WINAPI GetLight(DWORD, D3DLIGHT7 *) = 0;
    virtual HRESULT WINAPI SetRenderState(D3DRENDERSTATETYPE, DWORD) = 0;
    virtual HRESULT WINAPI GetRenderState(D3DRENDERSTATETYPE, DWORD *) = 0;
    virtual HRESULT WINAPI BeginStateBlock() = 0;
    virtual HRESULT WINAPI EndStateBlock(DWORD *) = 0;
    virtual HRESULT WINAPI PreLoad(IDirectDrawSurface7 *) = 0;
    virtual HRESULT WINAPI DrawPrimitive(D3DPRIMITIVETYPE, DWORD, void *, DWORD, DWORD) = 0;
    virtual HRESULT WINAPI DrawIndexedPrimitive(D3DPRIMITIVETYPE, DWORD, void *, DWORD, WORD *, DWORD, DWORD) = 0;
    virtual HRESULT WINAPI SetClipStatus(void *) = 0;
    virtual HRESULT WINAPI GetClipStatus(void *) = 0;
    virtual HRESULT WINAPI DrawPrimitiveStrided(D3DPRIMITIVETYPE, DWORD, void *, DWORD, DWORD) = 0;
    virtual HRESULT WINAPI DrawIndexedPrimitiveStrided(D3DPRIMITIVETYPE, DWORD, void *, DWORD, WORD *, DWORD,
                                                       DWORD) = 0;
    virtual HRESULT WINAPI DrawPrimitiveVB(D3DPRIMITIVETYPE, IDirect3DVertexBuffer7 *, DWORD, DWORD, DWORD) = 0;
    virtual HRESULT WINAPI DrawIndexedPrimitiveVB(D3DPRIMITIVETYPE, IDirect3DVertexBuffer7 *, DWORD, DWORD, WORD *,
                                                  DWORD, DWORD) = 0;
    virtual HRESULT WINAPI ComputeSphereVisibility(D3DVECTOR *, float *, DWORD, DWORD, DWORD *) = 0;
    virtual HRESULT WINAPI GetTexture(DWORD, IDirectDrawSurface7 **) = 0;
    virtual HRESULT WINAPI SetTexture(DWORD, IDirectDrawSurface7 *) = 0;
    virtual HRESULT WINAPI GetTextureStageState(DWORD, D3DTEXTURESTAGESTATETYPE, DWORD *) = 0;
    virtual HRESULT WINAPI SetTextureStageState(DWORD, D3DTEXTURESTAGESTATETYPE, DWORD) = 0;
    virtual HRESULT WINAPI ValidateDevice(DWORD *) = 0;
    virtual HRESULT WINAPI ApplyStateBlock(DWORD) = 0;
    virtual HRESULT WINAPI CaptureStateBlock(DWORD) = 0;
    virtual HRESULT WINAPI DeleteStateBlock(DWORD) = 0;
    virtual HRESULT WINAPI CreateStateBlock(DWORD, DWORD *) = 0;
    virtual HRESULT WINAPI Load(IDirectDrawSurface7 *, POINT *, IDirectDrawSurface7 *, RECT *, DWORD) = 0;
    virtual HRESULT WINAPI LightEnable(DWORD, BOOL) = 0;
    // more that isn't used
};

struct IDirect3DVertexBuffer7 : public IUnknown {
    virtual HRESULT WINAPI Lock(DWORD, void **, DWORD *) = 0;
    virtual HRESULT WINAPI Unlock() = 0;
    // more that isn't used
};

extern "C" {
HRESULT WINAPI DirectDrawCreateEx(GUID *, void **, const GUID &, IUnknown *);
typedef BOOL(WINAPI *LPDDENUMCALLBACKEXA)(GUID *, char *, char *, void *, HMONITOR__ *);
HRESULT WINAPI DirectDrawEnumerateExA(LPDDENUMCALLBACKEXA, void *, DWORD);
}
#ifndef DDENUM_ATTACHEDSECONDARYDEVICES     // VC6's <ddraw.h> has them already
#define DDENUM_ATTACHEDSECONDARYDEVICES 0x00000001
#define DDENUM_DETACHEDSECONDARYDEVICES 0x00000002
#define DDENUM_NONDISPLAYDEVICES 0x00000004
#endif

#endif
