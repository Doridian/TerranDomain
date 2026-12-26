// EEMouse: the mouse, gMouse. Only what others use of it is here yet; its base
// is RTSMouse.
#ifndef EE_EEMOUSE_H
#define EE_EEMOUSE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/GE2DPoint.h"

class EEMouse {
public:
    virtual ~EEMouse();

    const GE2DPoint &GetLocation() const { return mLocation; }

    GE2DPoint mLocation;                // 4  what 004afd04 looks for a unit under
    unsigned char mUnknownc[0x8c];
    U32 mUnknown98;                     // 98
    unsigned char mUnknown9c[4];
    volatile bool mIsInShiftMode;                // a0  EEMEnterShiftMode sets it, EEMExitShiftMode clears it
    unsigned char mUnknowna1[3];
    bool mUnknowna4;                    // a4 the edges of the screen don't move the camera
    unsigned char mUnknowna5[0x3b];
};

ASSERT_SIZE(EEMouse, 0xe0);

#endif
