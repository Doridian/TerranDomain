// DirectDraw's structures and constants that didn't change up to version 7, as src/dx7 uses them (the
// interfaces are in src/dx7/Direct3D7.h). See windows.h.
#ifndef TD_DDRAW_H
#define TD_DDRAW_H

#include "windows.h"
#include "mmsystem.h"

struct HMONITOR__;
struct IDirectDrawClipper;
struct IDirectDrawPalette;
struct IDirectDrawSurface7;
struct DDBLTBATCH;

struct DDCOLORKEY { DWORD dwColorSpaceLowValue, dwColorSpaceHighValue; };
struct DDPIXELFORMAT {
    DWORD dwSize, dwFlags, dwFourCC;
    union { DWORD dwRGBBitCount, dwYUVBitCount, dwZBufferBitDepth, dwAlphaBitDepth; };
    union { DWORD dwRBitMask, dwYBitMask, dwStencilBitDepth; };
    union { DWORD dwGBitMask, dwUBitMask, dwZBitMask; };
    union { DWORD dwBBitMask, dwVBitMask, dwStencilBitMask; };
    union { DWORD dwRGBAlphaBitMask, dwYUVAlphaBitMask, dwRGBZBitMask; };
};
struct DDBLTFX {
    DWORD dwSize, dwDDFX, dwROP, dwDDROP, dwRotationAngle, dwZBufferOpCode, dwZBufferLow, dwZBufferHigh,
        dwZBufferBaseDest, dwZDestConstBitDepth;
    union { DWORD dwZDestConst; IDirectDrawSurface7 *lpDDSZBufferDest; };
    DWORD dwZSrcConstBitDepth;
    union { DWORD dwZSrcConst; IDirectDrawSurface7 *lpDDSZBufferSrc; };
    DWORD dwAlphaEdgeBlendBitDepth, dwAlphaEdgeBlend, dwReserved, dwAlphaDestConstBitDepth;
    union { DWORD dwAlphaDestConst; IDirectDrawSurface7 *lpDDSAlphaDest; };
    DWORD dwAlphaSrcConstBitDepth;
    union { DWORD dwAlphaSrcConst; IDirectDrawSurface7 *lpDDSAlphaSrc; };
    union { DWORD dwFillColor, dwFillDepth, dwFillPixel; IDirectDrawSurface7 *lpDDSPattern; };
    DDCOLORKEY ddckDestColorkey, ddckSrcColorkey;
};

#define DD_OK 0
#define TD_DDERR(code) ((HRESULT)(0x88760000u | (code)))
#define DDERR_NOTLOCKED TD_DDERR(584)
#define DDERR_SURFACEBUSY TD_DDERR(430)
#define DDERR_SURFACELOST TD_DDERR(450)
#define DDERR_WASSTILLDRAWING TD_DDERR(540)
#define DDENUMRET_OK 1
#define DDSD_CAPS 0x00000001
#define DDSD_HEIGHT 0x00000002
#define DDSD_WIDTH 0x00000004
#define DDSD_BACKBUFFERCOUNT 0x00000020
#define DDSD_PIXELFORMAT 0x00001000
#define DDSD_CKSRCBLT 0x00010000
#define DDSD_MIPMAPCOUNT 0x00020000
#define DDSCAPS_COMPLEX 0x00000008
#define DDSCAPS_FLIP 0x00000010
#define DDSCAPS_OFFSCREENPLAIN 0x00000040
#define DDSCAPS_PRIMARYSURFACE 0x00000200
#define DDSCAPS_SYSTEMMEMORY 0x00000800
#define DDSCAPS_TEXTURE 0x00001000
#define DDSCAPS_3DDEVICE 0x00002000
#define DDSCAPS_VIDEOMEMORY 0x00004000
#define DDSCAPS_ZBUFFER 0x00020000
#define DDSCAPS_MIPMAP 0x00400000
#define DDSCAPS_LOCALVIDMEM 0x10000000
#define DDSCL_FULLSCREEN 0x00000001
#define DDSCL_ALLOWREBOOT 0x00000002
#define DDSCL_NORMAL 0x00000008
#define DDSCL_EXCLUSIVE 0x00000010
#define DDSCL_SETFOCUSWINDOW 0x00000080
#define DDSCL_SETDEVICEWINDOW 0x00000100
#define DDSCL_CREATEDEVICEWINDOW 0x00000200
#define DDPF_ALPHAPIXELS 0x00000001
#define DDPF_FOURCC 0x00000004
#define DDPF_RGB 0x00000040
#define DDPF_ZBUFFER 0x00000400
#define DDBD_32 0x00000100
#define DDCAPS_3D 0x00000001
#define DDCKEY_SRCBLT 0x00000008
#define DDFXCAPS_BLTARITHSTRETCHY 0x00000020
#define DDFXCAPS_BLTSHRINKX 0x00000080
#define DDFXCAPS_BLTSHRINKY 0x00000200
#define DDFXCAPS_BLTSTRETCHX 0x00000800
#define DDFXCAPS_BLTSTRETCHY 0x00002000
#define DDBLT_COLORFILL 0x00000400
#define DDBLT_KEYSRC 0x00008000
#define DDLOCK_WRITEONLY 0x00000020

typedef BOOL (*LPDDENUMCALLBACKA)(GUID *, LPSTR, LPSTR, LPVOID);
extern "C" HRESULT DirectDrawEnumerateA(LPDDENUMCALLBACKA, LPVOID);

#endif
