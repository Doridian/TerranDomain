// EEUCResource: a simple unit to gather from (class type 1).
#ifndef EE_EEUCRESOURCE_H
#define EE_EEUCRESOURCE_H

#include "EEUnitClass.h"

class EEUCResource : public EEUnitClass {
public:
    EEUCResource(DbObjectRow &row) : EEUnitClass(0, row, NULL) {}
    virtual ~EEUCResource() {}
    virtual S32 FUN_006264c1();
    virtual void FUN_006211d7(EEUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual void FUN_006225d3(EEUnit *unit);
};

ASSERT_SIZE(EEUCResource, 0x628);

#endif
