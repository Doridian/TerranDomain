// EECPAGOrder: what an attack group is to do with one of its subgroups at its
// next update. The name is its RTTI's.
#ifndef EE_EECPAGORDER_H
#define EE_EECPAGORDER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "EECPILocation.h"

class EECPAttackGroup;
class EECPAttackSubGroup;
class FSFile;

// EECPAGOrder::mKind (our names)
enum {
    kOrderRemove = 1,                   // the subgroup is given up
    kOrderSplit = 2,                    // some of its units become one of their own
    kOrderJoin = 3,                     // the other one's units go to it
    kOrderState6007 = 4,                // these set its state
    kOrderState1004 = 5,
    kOrderNewTask = 6,                  // it gets another task
    kOrderState = 7,                    // mState
    kOrderLoseUnit = 10
};

class EECPAGOrder {
public:
    EECPAGOrder();
    EECPAGOrder(const EECPAGOrder &other);
    virtual ~EECPAGOrder();
    EECPAGOrder &operator=(const EECPAGOrder &other);

    S32 FUN_00441d0b(U32 major, U32 minor, FSFile &file);       // loads it
    S32 FUN_00441dde(U32 major, U32 minor, EECPAttackGroup *group);     // after loading everything
    S32 FUN_00441e2d(U32 major, U32 minor, FSFile &file);       // saves it
    // these hold a reference; NULL lets go of it
    void FUN_00441f01(EECPAttackSubGroup *other);
    void FUN_00441f22(EECPAttackSubGroup *subGroup);
    void FUN_00441db2();
    void FUN_00441dc8();

    EECPILocation mLocation;            // 4
    EECPAttackSubGroup *mSubGroup;      // 1c   its number, until FUN_00441dde
    EECPAttackSubGroup *mOther;         // 20
    U32 mUnit;                          // 24   a unit's id
    S32 mUnknown28;                     // 28
    S32 mKind;                          // 2c   kOrderRemove and so on
    S32 mUnknown30;                     // 30
    U32 mState;                         // 34
    bool mIsSet;                        // 38   to be done still
};

ASSERT_SIZE(EECPAGOrder, 0x3c);

#endif
