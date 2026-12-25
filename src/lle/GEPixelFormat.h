// The colours of a pixel, by its format (lle's exports). The formats are in
// GESurface.h.
#ifndef LLE_GEPIXELFORMAT_H
#define LLE_GEPIXELFORMAT_H

#include "GEColor.h"

LLE_API U32 GEPackColor(U32 format, const GEColor &color, float opacity);
LLE_API U32 GEPackColor(U32 format, U32 red, U32 green, U32 blue, U32 alpha);
LLE_API unsigned char GEUnpackRed(U32 format, U32 pixel);
LLE_API unsigned char GEUnpackGreen(U32 format, U32 pixel);
LLE_API unsigned char GEUnpackBlue(U32 format, U32 pixel);
LLE_API unsigned char GEUnpackAlpha(U32 format, U32 pixel);

#endif
