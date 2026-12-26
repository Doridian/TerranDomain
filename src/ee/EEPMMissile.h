// EEPMMissile: how what flies to its target moves.
#ifndef EE_EEPMMISSILE_H
#define EE_EEPMMISSILE_H

#include "EEPhysicsModel.h"

class EEPMMissile : public EEPhysicsModel {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_00549a08(EEComplexUnit *unit) {}
    virtual void FUN_005498c4(EEComplexUnit *unit) {}
    virtual void FUN_00549e61(EEComplexUnit *unit) {}

private:
    void FUN_0054e6ce(EEComplexUnit *unit);         // straight on
    void FUN_0054e790(EEComplexUnit *unit);         // turns to its target
};

#endif
