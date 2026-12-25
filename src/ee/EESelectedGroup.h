// EESelectedGroup: the units a player has selected.
#ifndef EE_EESELECTEDGROUP_H
#define EE_EESELECTEDGROUP_H

#include "EEGroup.h"

class EESavedGroup;

// The order of the selected units: the ones that reach less far first.
class EESGUnitSorter {
public:
    virtual ~EESGUnitSorter() {}

    bool operator()(EEComplexUnit *const &left, EEComplexUnit *const &right) const { return FUN_005f91bc(left, right); }
    bool FUN_005f91bc(EEComplexUnit *const &left, EEComplexUnit *const &right) const;
};

class EESelectedGroup : public EEGroup {
public:
    EESelectedGroup(EEPlayer *player) : EEGroup(player)
    {
        mSavedGroup = NULL;
        mIsUnsorted = false;
        mChanged = 0;
    }
    virtual ~EESelectedGroup();
    virtual void FUN_005f62fd(EEComplexUnit *unit);
    virtual S32 FUN_005f667d(U32 major, U32 minor, FSFile &file);
    virtual void FUN_005f6dfc();
    virtual void FUN_005f6e9e(EEComplexUnit *unit);
    virtual S32 FUN_005f6f62(U32 major, U32 minor);
    virtual S32 FUN_005f6fea(U32 major, U32 minor, FSFile &file) const;
    virtual void FUN_005f912f();
    virtual void FUN_005f9383(EEComplexUnit *unit, bool isUnsorted);    // adds one that isn't in it yet

    EESelectedGroup &FUN_005f92ff(EESelectedGroup *other);      // the same units as the other
    void FUN_005f9329(EEComplexUnit *unit, bool isUnsorted);    // adds one, perhaps out of order
    void FUN_005f93b0(EESavedGroup *group, bool isKept);        // takes over a saved group's units
    unsigned short FUN_005f93f3();                              // the path finding's area they are in
    void FUN_005f95d3();                                        // sorts them
    void FUN_005f969d();                                        // shows what a wonder's effect reaches
    void FUN_005f98c7(EEComplexUnit *unit);                     // the same after a change, if it's a building
    void FUN_005f9c29(EESGUnitSorter sorter);

    EESavedGroup *mSavedGroup;                                  // 3c  the one it's the same as, or NULL
    U32 mChanged;                                               // 40  when it last did
    bool mIsUnsorted;                                           // 44
};

ASSERT_SIZE(EESelectedGroup, 0x48);

#endif
