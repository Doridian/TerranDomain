// EECPResourceManager: which citizen of a computer player gathers what. It
// isn't decompiled yet: this is only what others need of it.
#ifndef EE_EECPRESOURCEMANAGER_H
#define EE_EECPRESOURCEMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEComplexUnit;
class EECPCivilizationManager;

class EECPResourceManager {
public:
    EECPResourceManager(EEComputerPlayer *player, EECPCivilizationManager *civilization);
    virtual ~EECPResourceManager();

    void FUN_0048b344(EEComplexUnit *unit);
    bool FUN_0048b367(EEComplexUnit *unit);         // finds something else to do for a citizen
    void FUN_0048b6e8(S32 resource, S32 amount);    // the player has more of a resource
    void FUN_0048c595(S32 resource, S32 amount);    // it's to have paid as much
    void FUN_0048c75b();
    void FUN_0048ce8f(EEComplexUnit *unit);

    unsigned char mUnknown4[0x184];
    bool mIsActive;                     // 188  it has chosen the task
    unsigned char mUnknown189[3];
};

ASSERT_SIZE(EECPResourceManager, 0x18c);

#endif
