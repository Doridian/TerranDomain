// EECPWallManager: a computer player's walls and gates. It isn't decompiled
// yet: this is only what others need of it.
#ifndef EE_EECPWALLMANAGER_H
#define EE_EECPWALLMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"

class EEComplexUnit;

class EECPWallManager {
public:
    virtual ~EECPWallManager();

    void FUN_00498017(EEComplexUnit *building);     // it's finished

    unsigned char mUnknown4[0x84];
};

ASSERT_SIZE(EECPWallManager, 0x88);

#endif
