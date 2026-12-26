// EEDoppelganger: what a player still sees of a unit that isn't in its sight.
// It isn't decompiled yet: this is only what orders need of it.
#ifndef EE_EEDOPPELGANGER_H
#define EE_EEDOPPELGANGER_H

#include "../common/Types.h"

class EEUnit;

class EEDoppelganger {
public:
    virtual ~EEDoppelganger();

    EEUnit *GetUnit() const { return mUnit; }

    U32 mUnknown4;
    EEUnit *mUnit;                  // 8  the unit it is of
};

#endif
