// EEPMLand: how what goes on land moves.
#ifndef EE_EEPMLAND_H
#define EE_EEPMLAND_H

#include "EEPhysicsModel.h"

class EEPMLand : public EEPhysicsModel {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_00549a08(EEComplexUnit *unit);
    virtual void FUN_0054da82(EEComplexUnit *unit);
    virtual void FUN_0054ddff(EEComplexUnit *unit);
    virtual void FUN_005498c4(EEComplexUnit *unit);
    virtual void FUN_00549e61(EEComplexUnit *unit);
    virtual void FUN_0054de35(EEComplexUnit *unit);
    virtual void FUN_0054e0f1(EEComplexUnit *unit);
    virtual bool FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw);
};

#endif
