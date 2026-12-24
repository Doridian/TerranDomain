// EEUCBasicCitizen: what citizens and fishing boats have in common.
#ifndef EE_EEUCBASICCITIZEN_H
#define EE_EEUCBASICCITIZEN_H

#include "EEUnitClass.h"

class EEUCBasicCitizen : public EEUnitClass {
public:
    EEUCBasicCitizen(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    virtual ~EEUCBasicCitizen() {}
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCBasicCitizen, 0x628);

#endif
