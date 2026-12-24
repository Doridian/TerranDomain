// EEAEManager: the area effects, db\dbareaeffect.dat. It isn't decompiled yet:
// this is only what the units need of it.
#ifndef EE_EEAEMANAGER_H
#define EE_EEAEMANAGER_H

#include "../common/Types.h"

class EEAEManager {
public:
    void FUN_00663cd4(U32 index);       // references the effect's media
    void FUN_00663d94(U32 index);       // lets go of them
};

extern EEAEManager DAT_00917548;

#endif
