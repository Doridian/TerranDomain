// EEAServerMigration: the host is gone, and another player's game takes over (from RTTI).
#ifndef EE_EEASERVERMIGRATION_H
#define EE_EEASERVERMIGRATION_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EEAServerMigration : public EEAction {
public:
    EEAServerMigration();
    virtual ~EEAServerMigration();

    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}
};

ASSERT_SIZE(EEAServerMigration, 0xc);

#endif
