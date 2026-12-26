// EEMouse: the mouse, gMouse, with the pointers of this game.
// "Empire Earth\Graphics Thread\", next to EEGraphics.
#ifndef EE_EEMOUSE_H
#define EE_EEMOUSE_H

#include "RTSMouse.h"

const U32 kEEMousePointerCount = 14;

class EEMouse : public RTSMouse {
public:
    EEMouse();
    virtual ~EEMouse() {}
    virtual S32 FUN_00510abc(GEScreen *screen);             // 004ffede
    virtual S32 FUN_00510e04();                             // 004fff25
    virtual GESurface *FUN_005109e3(U32 pointer) const;     // 004ffebe

    const GE2DPoint &GetLocation() const { return mPosition; }

    GESurface *mUnknowna8[kEEMousePointerCount];            // a8 the pointers after RTSMouse's
};

ASSERT_SIZE(EEMouse, 0xe0);

#endif
