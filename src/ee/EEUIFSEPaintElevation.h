// EEUIFSEPaintElevation: the part of the screen with the world, for raising and lowering the ground (from RTTI).
// The left button paints the elevation that is chosen, the right one draws a place up and down.
#ifndef EE_EEUIFSEPAINTELEVATION_H
#define EE_EEUIFSEPAINTELEVATION_H

#include "../common/StaticAssert.h"
#include "../lle/GE3DPlane.h"
#include "EEUIFSEPaint.h"

class EEUIFSEPaintElevation : public EEUIFSEPaint {
public:
    EEUIFSEPaintElevation(EEAScroll *scroll, Class_005900bb *brush, U32 id, const GE2DPoint &location, U32 width,
                          U32 height, UIForm *form, U32 index);
    virtual ~EEUIFSEPaintElevation();

protected:
    virtual S32 MouseLButtonUp();
    virtual S32 MouseMove(const GE2DPoint &location);
    virtual S32 MouseRButtonDown();
    virtual S32 MouseRButtonUp();
    virtual EESEAPaint *FUN_0059428d();

private:
    GE3DPlane mPlane;                           // bc through the tile, across the view (these are our names)
    U32 mDrawnTileX;                            // d4 the tile the right button draws
    U32 mDrawnTileY;                            // d8
    U32 mDrawnSize;                             // dc and the tiles around it
    signed char mDrawnLevel;                    // e0 its elevation before
};

ASSERT_SIZE(EEUIFSEPaintElevation, 0xe4);

#endif
