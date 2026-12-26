// EEUCMissile: a missile (class type 12).
#ifndef EE_EEUCMISSILE_H
#define EE_EEUCMISSILE_H

#include "EEUnitClass.h"
#include "EEPhysicsModel.h"

class EEUCMissile : public EEUnitClass {
public:
    EEUCMissile(DbObjectRow &row) : EEUnitClass(1, row, EEPhysicsModel::Get(kPhysicsModelMissile)) {}
    virtual ~EEUCMissile() {}
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_006211ec(EEUnit *unit);
    virtual void FUN_00622544(EEUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual bool FUN_00606109(EEComplexUnit *unit, const GE3DPoint &target);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_00605c01(EEComplexUnit *unit);
    virtual bool FUN_00605e0c(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCMissile, 0x628);

#endif
