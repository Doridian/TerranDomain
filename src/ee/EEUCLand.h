// EEUCLand: a land unit (class type 5, 8, 15).
#ifndef EE_EEUCLAND_H
#define EE_EEUCLAND_H

#include "EEUnitClass.h"
#include "EEPhysicsModel.h"

class EEUCLand : public EEUnitClass {
public:
    EEUCLand(DbObjectRow &row) : EEUnitClass(1, row, EEPhysicsModel::Get(kPhysicsModelLand)) {}
    virtual ~EEUCLand() {}
    virtual bool Slot10();
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_00604e69(EEComplexUnit *unit);
#ifdef PORT
    virtual void FUN_0061ad41(EEComplexUnit *unit);
#endif
    virtual void FUN_00606844(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCLand, 0x628);

#endif
