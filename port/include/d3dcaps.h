// What a Direct3D device can do with triangles or lines. See d3dtypes.h.
#ifndef TD_D3DCAPS_H
#define TD_D3DCAPS_H

#include "windows.h"

struct D3DPRIMCAPS {
    DWORD dwSize, dwMiscCaps, dwRasterCaps, dwZCmpCaps, dwSrcBlendCaps, dwDestBlendCaps, dwAlphaCmpCaps, dwShadeCaps,
        dwTextureCaps, dwTextureFilterCaps, dwTextureBlendCaps, dwTextureAddressCaps, dwStippleWidth, dwStippleHeight;
};

#endif
