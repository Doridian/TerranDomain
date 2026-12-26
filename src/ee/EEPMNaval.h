// EEPMNaval: how ships move.
#ifndef EE_EEPMNAVAL_H
#define EE_EEPMNAVAL_H

#include "EEPhysicsModel.h"

class EEPMNaval : public EEPhysicsModel {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_0054c45c(EEComplexUnit *unit);
    virtual void FUN_00549a08(EEComplexUnit *unit);
    virtual void FUN_0054da82(EEComplexUnit *unit);
    virtual void FUN_005480a2(EEComplexUnit *unit, float pitch, float newPitch, float &velocity, float &result);
    virtual S32 FUN_0054f7c7(EEComplexUnit *unit, float velocity, float angle);
    virtual void FUN_0054ddff(EEComplexUnit *unit);
    virtual void FUN_005498c4(EEComplexUnit *unit);
    virtual bool FUN_00548a3c(EEComplexUnit *unit, EEComplexUnit *other);
    virtual void FUN_0054d136(EEComplexUnit *unit);
    virtual void FUN_00549e61(EEComplexUnit *unit);
    virtual void FUN_0054de35(EEComplexUnit *unit);
    virtual void FUN_0054e0f1(EEComplexUnit *unit);
    virtual bool FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw);
};

#endif
