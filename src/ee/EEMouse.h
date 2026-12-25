// EEMouse: the mouse, gMouse. Only what others use of it is here yet; its base
// is RTSMouse.
#ifndef EE_EEMOUSE_H
#define EE_EEMOUSE_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEMouse {
public:
    virtual ~EEMouse();

    unsigned char mUnknown4[0x94];
    U32 mUnknown98;                     // 98
    unsigned char mUnknown9c[4];
    volatile bool mIsInShiftMode;                // a0  EEMEnterShiftMode sets it, EEMExitShiftMode clears it
    unsigned char mUnknowna1[0x3f];
};

ASSERT_SIZE(EEMouse, 0xe0);

#endif
