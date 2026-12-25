// EESelectedGroup: the units a player has selected. It isn't decompiled yet: this is
// only what units need of it, without its bases.
#ifndef EE_EESELECTEDGROUP_H
#define EE_EESELECTEDGROUP_H

#include "../common/Types.h"

class EEComplexUnit;

class EESelectedGroup {
public:
    virtual ~EESelectedGroup();
    virtual void FUN_005f62fd(EEComplexUnit *unit);
    virtual void FUN_005f6409(S32);
    virtual bool FUN_005f6507(EEComplexUnit *unit);     // whether the unit is in it

    EESelectedGroup &FUN_005f92ff(EESelectedGroup *other);      // the same units as the other
};

#endif
