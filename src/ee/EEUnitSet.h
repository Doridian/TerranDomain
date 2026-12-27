// EEUnitSetManager: which sets a kind of unit is in, db\dbunitset.dat. It
// isn't decompiled yet: this is only what the unit classes need of it.
#ifndef EE_EEUNITSET_H
#define EE_EEUNITSET_H

#include "../common/Types.h"

#include <set>
#include <vector>

class FSFile;

class EEUnitSet {
public:
    bool FUN_0052bfa4(S32 object);              // whether it is in it
    bool FUN_0042e394() const { return mFamilies.size() == 0 && mClasses.size() == 0; }     // whether it's empty

    U32 mUnknown0;
    std::set<S32> mFamilies;                    // 4    (our names)
    std::set<S32> mClasses;                     // 10
};

class EEUnitSetManager {
public:
    EEUnitSet *GetSet(U32 set)                  // the same, inline (our name)
    {
        if (mSets.size() > set)
            return mSets[set];
        else
            return NULL;
    }
    U32 FUN_0040dd91() const { return mSets.size(); }
    EEUnitSet *FUN_0040dd73(U32 set)            // NULL without
    {
        return set < FUN_0040dd91() ? mSets[set] : NULL;
    }
    S32 FUN_0052c0a3(FSFile &file);             // reads the sets
    bool FUN_004a7618(S32 object, S32 set);     // whether it is in it

    unsigned char mUnknown0[4];
    std::vector<EEUnitSet *> mSets;             // 4
};

extern EEUnitSetManager DAT_00917570;

#endif
