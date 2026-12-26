// EEPMSubmergedNaval: how submarines move.
#ifndef EE_EEPMSUBMERGEDNAVAL_H
#define EE_EEPMSUBMERGEDNAVAL_H

#include "EEPhysicsModel.h"

class EEPMSubmergedNaval : public EEPhysicsModel {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_00549a08(EEComplexUnit *unit);
    virtual void FUN_0054da82(EEComplexUnit *unit);
    virtual void FUN_0054ddff(EEComplexUnit *unit);
    virtual void FUN_005498c4(EEComplexUnit *unit);
    virtual bool FUN_00549179(EEComplexUnit *unit, EEComplexUnit *other) { return EEPhysicsModel::FUN_00549179(unit, other); }
    virtual bool FUN_00548a3c(EEComplexUnit *unit, EEComplexUnit *other) { return EEPhysicsModel::FUN_00548a3c(unit, other); }
    virtual void FUN_00549e61(EEComplexUnit *unit);
    virtual void FUN_0054de35(EEComplexUnit *unit);
    virtual void FUN_0054e0f1(EEComplexUnit *unit);
    virtual bool FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw);

protected:
    // the unit's depth, or how much nearer to it a tick brings it
    void FUN_005513ad(EEComplexUnit *unit, GE3DPoint &location);
};

#endif
