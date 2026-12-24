// GE2DVertex: a corner of a flat thing on the screen, as the renderer takes it
// (lle's exports).
#ifndef LLE_GE2DVERTEX_H
#define LLE_GE2DVERTEX_H

#include "GE2DPoint.h"
#include "GEColor.h"
#include "GETextureCoordinate.h"

struct LLE_API GE2DVertex {
    GE2DVertex() {}
    ~GE2DVertex() {}

    GE2DPoint mLocation;
    GEColor mColor;
    GEColor mSpecularColor;
    GETextureCoordinate mTextureCoordinate;
    float mUnknown28;
    float mUnknown2c;
    float mUnknown30;
};

ASSERT_SIZE(GE2DVertex, 0x34);

#endif
