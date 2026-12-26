// EEPMProjectile: how what flies in an arc moves.
#ifndef EE_EEPMPROJECTILE_H
#define EE_EEPMPROJECTILE_H

#include "EEPhysicsModel.h"

class EEPMProjectile : public EEPhysicsModel {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_00549a08(EEComplexUnit *unit) {}
    virtual void FUN_0054ddff(EEComplexUnit *unit);
    virtual void FUN_005498c4(EEComplexUnit *unit) {}
    virtual void FUN_00549e61(EEComplexUnit *unit) {}
};

#endif
