// EEUCHelicopterPriest: a priest in the air (class type 26).
#ifndef EE_EEUCHELICOPTERPRIEST_H
#define EE_EEUCHELICOPTERPRIEST_H

#include "EEUCBasicPriest.h"
#include "EEPhysicsModel.h"

class EEUCHelicopterPriest : public EEUCBasicPriest {
public:
    EEUCHelicopterPriest(DbObjectRow &row) : EEUCBasicPriest(row, EEPhysicsModel::Get(kPhysicsModelHelicopter)) {}
    virtual float FUN_00605655(EEComplexUnit *unit, GE3DPoint &point);
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
    virtual bool FUN_006264ed();
    virtual S32 FUN_00605692();
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCHelicopterPriest, 0x628);

#endif
