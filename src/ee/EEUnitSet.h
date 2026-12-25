// EEUnitSetManager: which sets a kind of unit is in, db\dbunitset.dat. It
// isn't decompiled yet: this is only what the unit classes need of it.
#ifndef EE_EEUNITSET_H
#define EE_EEUNITSET_H

#include "../common/Types.h"

class EEUnitSet {
public:
    bool FUN_0052bfa4(S32 object);              // whether it is in it
};

class EEUnitSetManager {
public:
    EEUnitSet *FUN_0040dd73(U32 set);           // NULL without
    bool FUN_004a7618(S32 object, S32 set);     // whether it is in it
};

extern EEUnitSetManager DAT_00917570;

#endif
