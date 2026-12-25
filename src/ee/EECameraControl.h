// EECameraControl: the camera of the game's view. It isn't decompiled yet: this is
// only what units need of it.
#ifndef EE_EECAMERACONTROL_H
#define EE_EECAMERACONTROL_H

#include "../common/Types.h"

class EEUnit;

class EECameraControl {
public:
    void FUN_0051ee2e();                        // lets go of mUnknownd0
    void FUN_0051ee45();                        // and of mUnknownd4

    unsigned char mUnknown0[0xd0];
    EEUnit *mUnknownd0;                         // d0 the unit it looks at
    EEUnit *mUnknownd4;                         // d4 and the one it follows
};

#endif
