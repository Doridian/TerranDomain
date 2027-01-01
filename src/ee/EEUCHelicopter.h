// EEUCHelicopter: a helicopter (class type 7).
#ifndef EE_EEUCHELICOPTER_H
#define EE_EEUCHELICOPTER_H

#include "EEUnitClass.h"
#include "EEPhysicsModel.h"

class EEUCHelicopter : public EEUnitClass {
public:
#ifdef PORT
    EEUCHelicopter(DbObjectRow &row, EEPhysicsModel *model = EEPhysicsModel::Get(kPhysicsModelHelicopter))
        : EEUnitClass(1, row, model)
    {
    }
    static KEPT GetHeightFor(EEComplexUnit *unit, GE3DPoint &point, float lowest);      // FUN_00605655 (our name)
#else
    EEUCHelicopter(DbObjectRow &row) : EEUnitClass(1, row, EEPhysicsModel::Get(kPhysicsModelHelicopter)) {}
#endif
    virtual ~EEUCHelicopter() {}
    virtual bool Slot10();
    virtual KEPT FUN_00605655(EEComplexUnit *unit, GE3DPoint &point);
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
    virtual bool FUN_006264ed();
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual S32 FUN_0062462b(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCHelicopter, 0x628);

#endif
