// EEPCalamityHelper: the calamities that are going on, as a saved game has them:
// those of EECalamityManager, then the EEContagionManager.
#ifndef EE_EEPCALAMITYHELPER_H
#define EE_EEPCALAMITYHELPER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSPersistent.h"

#include <vector>

class EECalamity;
class EEContagionManager;
class FSFile;

class EEPCalamityHelper : public FSPersistent {
public:
    EEPCalamityHelper();
    virtual S32 Load(U32 major, U32 minor, FSFile *file);
    virtual S32 RepairPointers(U32 major, U32 minor);           // finds their units, and starts what goes on
    virtual S32 Save(U32 major, U32 minor, FSFile *file);
    virtual ~EEPCalamityHelper();
    virtual FSPersistent *CreateDefault() const;

    EEPCalamityHelper &operator=(const EEPCalamityHelper &other);

    void FUN_0053d082();                                        // deletes mUnknown8
    void FUN_0053d0a2();                                        // and mUnknownc
    void FUN_0053d0b9();                                        // both, for a new EEContagionManager

    std::vector<EECalamity *> *mUnknown8;                       // 8 those of a loaded game
    EEContagionManager *mUnknownc;                              // c
};

ASSERT_SIZE(EEPCalamityHelper, 0x10);

#endif
