// Text on a picture in memory, for the renderer's surfaces.
#ifndef TD_GDI_H
#define TD_GDI_H

#include "Platform.h"

// The picture stays the caller's; the format is one of GESurface.h's.
HDC PlatformCreateDC(unsigned char *pixels, unsigned int width, unsigned int height, unsigned int bytesPerRow, unsigned int format);
void PlatformDeleteDC(HDC);

#endif
