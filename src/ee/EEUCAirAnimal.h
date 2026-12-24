// EEUCAirAnimal: a bird (class type 28).
#ifndef EE_EEUCAIRANIMAL_H
#define EE_EEUCAIRANIMAL_H

#include "EEUCAirplane.h"
#include "EEPhysicsModel.h"

class EEUCAirAnimal : public EEUCAirplane {
public:
    EEUCAirAnimal(DbObjectRow &row) : EEUCAirplane(row, EEPhysicsModel::Get(kPhysicsModelAirAnimal)) {}
    virtual void FUN_00608392(GE3DPoint &point);
    virtual bool Slot10();
    virtual float FUN_00605655(EEComplexUnit *unit, GE3DPoint &point);
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_006213d8(EEComplexUnit *unit, float distance);
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCAirAnimal, 0x628);

#endif
