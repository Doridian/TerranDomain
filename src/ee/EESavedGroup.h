// EESavedGroup: a group that a player has saved under a number, to select it
// again later.
#ifndef EE_EESAVEDGROUP_H
#define EE_EESAVEDGROUP_H

#include "EEGroup.h"

class EESelectedGroup;

class EESavedGroup : public EEGroup {
public:
    EESavedGroup(EEPlayer *player, U32 number);
    virtual ~EESavedGroup();
    virtual void FUN_005f62fd(EEComplexUnit *unit);
    virtual S32 FUN_005f667d(U32 major, U32 minor, FSFile &file);
    virtual void FUN_005f6e9e(EEComplexUnit *unit);
    virtual S32 FUN_005f6f62(U32 major, U32 minor);
    virtual S32 FUN_005f6fea(U32 major, U32 minor, FSFile &file) const;
    virtual void FUN_005f912f();

    void FUN_005f9097(EESelectedGroup *selection);              // makes it the selected units

    U32 mNumber;                                                // 3c  from 1
};

ASSERT_SIZE(EESavedGroup, 0x40);

#endif
