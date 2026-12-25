// D3DVERTEX_STD_COLOR (the exports' name): what everything is drawn from.
#ifndef DX7_DX7VERTEX_H
#define DX7_DX7VERTEX_H

#include "Direct3D7.h"

// The same as D3DVERTEX with a colour in it, alpha, red, green and blue from
// the highest byte.
struct D3DVERTEX_STD_COLOR {
    float x;
    float y;
    float z;
    float nx;
    float ny;
    float nz;
    D3DCOLOR color;
    float tu;
    float tv;
};

ASSERT_SIZE(D3DVERTEX_STD_COLOR, 0x24);

#define D3DFVF_STD_COLOR (D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1)

#endif
