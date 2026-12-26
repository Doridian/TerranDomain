// EEPMAirAnimal: how birds move.
#ifndef EE_EEPMAIRANIMAL_H
#define EE_EEPMAIRANIMAL_H

#include "EEPMAirplane.h"

class EEPMAirAnimal : public EEPMAirplane {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_005484d9(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float &left,
                              float &velocity, float &yaw, bool isSideways);
    virtual S32 FUN_00548645(EEComplexUnit *unit, float distance, float angle);
    virtual void FUN_0054ddff(EEComplexUnit *unit) { EEPMAirplane::FUN_0054ddff(unit); }
    virtual void FUN_005498c4(EEComplexUnit *unit) { EEPMAirplane::FUN_005498c4(unit); }
    virtual void FUN_0054de35(EEComplexUnit *unit) { EEPMAirplane::FUN_0054de35(unit); }
    virtual float FUN_0054b4ea(EEComplexUnit *unit, float pitch) { return EEPMAirplane::FUN_0054b4ea(unit, pitch); }
    virtual float FUN_0055108f(EEComplexUnit *unit, float velocity) { return EEPMAirplane::FUN_0055108f(unit, velocity); }
};

#endif
