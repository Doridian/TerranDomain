// EEAirTrafficControl: an airport's queue of planes that want to land. It
// isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEAIRTRAFFICCONTROL_H
#define EE_EEAIRTRAFFICCONTROL_H

#include "../common/Types.h"

class EEComplexUnit;

class EEAirTrafficControl {
public:
    void FUN_005428b2(EEComplexUnit *unit);             // one more airport
    void FUN_00542bc2(EEComplexUnit *unit, S32);        // a plane doesn't wait any more
    void FUN_00543a92(EEComplexUnit *unit);             // an airport less

    unsigned char mUnknown0[0x18];
    S32 mUnknown18;                                     // 18  the places it has
    S32 mUnknown1c;                                     // 1c  those taken
};

#endif
