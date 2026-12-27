// EEUnitSetManager: which sets a kind of unit is in, db\dbunitset.dat.
// A set is a list of families of units less some classes, or a list of classes, and may take in another set
// and leave out what's in a third.
#ifndef EE_EEUNITSET_H
#define EE_EEUNITSET_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UWideString.h"

#include <set>
#include <vector>

class FSFile;

// What's done with each class of a set
class EEUnitSetFunctor {
public:
    virtual bool operator()(U32 unitClass) = 0;         // false: no more
};

class EEUnitSet {
public:
    EEUnitSet();
    virtual ~EEUnitSet();

    void FUN_0052beed(U32 family);              // puts a family in it
    void FUN_0052bf1a(U32 unitClass);           // and a class: into it, or with families out of it
    void FUN_0052bf39(EEUnitSetFunctor *functor);   // for each class in it
    void FUN_0052bf71();                        // empties it
    bool FUN_0052bfa4(U32 unitClass);           // whether a class is in it. Everything is in one without a list
    bool FUN_0042e394() const { return mFamilies.size() == 0 && mClasses.size() == 0; }     // whether it's empty
    const char *GetName() const { return mName; }        // (our name)

    std::set<U32> mFamilies;                    // 4    (our names)
    std::set<U32> mClasses;                     // 10
    UWideString mName;                          // 1c
    EEUnitSet *mIncluded;                       // 30
    EEUnitSet *mExcluded;                       // 34
    bool mHasFamilies;                          // 38
    bool mUnknown39;                            // 39   the row's field_b4
};

ASSERT_SIZE(EEUnitSet, 0x3c);

// The sets that a row takes in and leaves out, by their numbers, until all are read (our names)
struct SetLinks_0052c0a3 {
    SetLinks_0052c0a3() : mIncluded(0), mExcluded(0) {}
    SetLinks_0052c0a3(S32 included, S32 excluded) : mIncluded(included), mExcluded(excluded) {}

    S32 mIncluded;
    S32 mExcluded;
};

class EEUnitSetManager {
public:
    virtual ~EEUnitSetManager();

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
    bool FUN_0066ad2f(U32 set, EEUnitSetFunctor *functor);  // for each class in it
    bool FUN_004a7618(S32 object, S32 set);     // whether it is in it

    std::vector<EEUnitSet *> mSets;             // 4
};

extern EEUnitSetManager DAT_00917570;

#endif
