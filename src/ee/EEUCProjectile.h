// EEUCProjectile: what a unit shoots (class type 9).
#ifndef EE_EEUCPROJECTILE_H
#define EE_EEUCPROJECTILE_H

#include "EEUnitClass.h"
#include "EEPhysicsModel.h"

class EEUCProjectile : public EEUnitClass {
public:
    EEUCProjectile(DbObjectRow &row) : EEUnitClass(1, row, EEPhysicsModel::Get(kPhysicsModelProjectile)) {}
    virtual ~EEUCProjectile() {}
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_006211ec(EEUnit *unit);
    virtual void FUN_00622544(EEUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual bool FUN_00606109(EEComplexUnit *unit, const GE3DPoint &target);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_006078f9(EEComplexUnit *unit);
    virtual bool FUN_00607a5c(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCProjectile, 0x628);

#endif
