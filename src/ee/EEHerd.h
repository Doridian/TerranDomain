// EEHerd: the animals that stay together. It isn't decompiled yet: this is only
// what others need of it.
#ifndef EE_EEHERD_H
#define EE_EEHERD_H

#include "../common/Types.h"

class EEComplexUnit;

class EEHerd {
public:
    bool FUN_004a00b0(EEComplexUnit *unit);         // whether the unit is one of it

    unsigned char mUnknown0[0xf6];
    U16 mUnknownf6;                                 // f6  its id
};

#endif
