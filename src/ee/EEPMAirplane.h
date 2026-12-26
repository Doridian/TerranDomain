// EEPMAirplane: how aircraft move, which cannot stand still.
#ifndef EE_EEPMAIRPLANE_H
#define EE_EEPMAIRPLANE_H

#include "EEPhysicsModel.h"

class GETransformation;

class EEPMAirplane : public EEPhysicsModel {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_0054c45c(EEComplexUnit *unit) {}
    virtual void FUN_00549a08(EEComplexUnit *unit) {}
    virtual void FUN_0054da82(EEComplexUnit *unit);
    virtual void FUN_005484d9(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float &left,
                              float &velocity, float &yaw, bool isSideways);
    virtual S32 FUN_00548645(EEComplexUnit *unit, float distance, float angle);
    virtual void FUN_0054ddff(EEComplexUnit *unit);
    virtual void FUN_005498c4(EEComplexUnit *unit);
    virtual void FUN_0054d136(EEComplexUnit *unit) {}
    virtual void FUN_00549e61(EEComplexUnit *unit) {}
    virtual void FUN_0054de35(EEComplexUnit *unit);
    virtual void FUN_0054e0f1(EEComplexUnit *unit) {}
    // what's shown of its pitch, and how far it leans into a turn
    virtual float FUN_0054b4ea(EEComplexUnit *unit, float pitch);
    virtual float FUN_0055108f(EEComplexUnit *unit, float velocity);

protected:
    bool FUN_0054ba1e(EEComplexUnit *unit);         // whether it has to follow its carrier
    void FUN_0054b25a(EEComplexUnit *unit);         // moves it along
    void FUN_0054bb4d(const GETransformation &location, const GE3DPoint &point, EEComplexUnit *unit, float distance);
};

#endif
