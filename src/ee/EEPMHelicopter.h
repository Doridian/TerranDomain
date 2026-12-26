// EEPMHelicopter: how helicopters move.
#ifndef EE_EEPMHELICOPTER_H
#define EE_EEPMHELICOPTER_H

#include "EEPhysicsModel.h"

class EEPMHelicopter : public EEPhysicsModel {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_0054c45c(EEComplexUnit *unit);         // moves it down by how it bobs, which it takes further
    virtual void FUN_00549a08(EEComplexUnit *unit);
    virtual void FUN_0054da82(EEComplexUnit *unit);
    virtual S32 FUN_00548645(EEComplexUnit *unit, float distance, float angle);
    virtual void FUN_0054ddff(EEComplexUnit *unit);
    virtual void FUN_005498c4(EEComplexUnit *unit);
    virtual bool FUN_00549179(EEComplexUnit *unit, EEComplexUnit *other)
    {
        return EEPhysicsModel::FUN_00549179(unit, other);
    }
    virtual bool FUN_00548a3c(EEComplexUnit *unit, EEComplexUnit *other)
    {
        return EEPhysicsModel::FUN_00548a3c(unit, other);
    }
    virtual void FUN_0054d136(EEComplexUnit *unit);         // and up again
    virtual void FUN_00549e61(EEComplexUnit *unit) { EEPhysicsModel::FUN_00549e61(unit); }
    virtual void FUN_0054de35(EEComplexUnit *unit);
    virtual void FUN_0054e0f1(EEComplexUnit *unit);
    virtual float FUN_0054b4ea(EEComplexUnit *unit, float pitch);
    virtual float FUN_0055108f(EEComplexUnit *unit, float velocity);
};

#endif
