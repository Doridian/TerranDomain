// EEPMBuilding: how buildings move.
#ifndef EE_EEPMBUILDING_H
#define EE_EEPMBUILDING_H

#include "EEPhysicsModel.h"

class EEPMBuilding : public EEPhysicsModel {
public:
    virtual void FUN_00549a08(EEComplexUnit *unit);
    virtual void FUN_0054ddff(EEComplexUnit *unit);
    virtual void FUN_005498c4(EEComplexUnit *unit);
    virtual void FUN_00549e61(EEComplexUnit *unit);
};

#endif
