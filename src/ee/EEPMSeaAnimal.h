// EEPMSeaAnimal: how whales and fish move.
#ifndef EE_EEPMSEAANIMAL_H
#define EE_EEPMSEAANIMAL_H

#include "EEPMSubmergedNaval.h"

class EEPMSeaAnimal : public EEPMSubmergedNaval {
public:
    virtual void FUN_0054d7ae(EEComplexUnit *unit);
    virtual void FUN_00549a08(EEComplexUnit *unit) { EEPMSubmergedNaval::FUN_00549a08(unit); }
    virtual void FUN_0054da82(EEComplexUnit *unit) { EEPMSubmergedNaval::FUN_0054da82(unit); }
    virtual void FUN_005484d9(EEComplexUnit *unit, const GE3DPoint &from, const GE3DPoint &to, float &left,
                              float &velocity, float &yaw, bool isSideways);
    virtual float FUN_0054858e(EEComplexUnit *unit, float distance, float angle);
    virtual S32 FUN_00548645(EEComplexUnit *unit, float distance, float angle);
    virtual S32 FUN_0054f7c7(EEComplexUnit *unit, float velocity, float angle)
    {
        return EEPMSubmergedNaval::Slot2c(unit, velocity, angle);
    }
    virtual S32 Slot2c(EEComplexUnit *unit, float velocity, float angle)
    {
        return EEPMSubmergedNaval::Slot2c(unit, velocity, angle);
    }
    virtual void FUN_0054ddff(EEComplexUnit *unit) { EEPMSubmergedNaval::FUN_0054ddff(unit); }
    virtual void FUN_005488d1(EEComplexUnit *unit) { EEPMSubmergedNaval::FUN_005488d1(unit); }
    virtual void FUN_005498c4(EEComplexUnit *unit) { EEPMSubmergedNaval::FUN_005498c4(unit); }
    virtual void FUN_00549e61(EEComplexUnit *unit) { EEPMSubmergedNaval::FUN_00549e61(unit); }
    virtual void FUN_0054de35(EEComplexUnit *unit) { EEPMSubmergedNaval::FUN_0054de35(unit); }
    virtual void FUN_0054e0f1(EEComplexUnit *unit) { EEPMSubmergedNaval::FUN_0054e0f1(unit); }
    virtual bool FUN_00549ff3(EEComplexUnit *unit, const GEVector &offset, GE3DPoint &location, float &yaw)
    {
        return EEPMSubmergedNaval::FUN_00549ff3(unit, offset, location, yaw);
    }
    virtual float FUN_0054b4ea(EEComplexUnit *unit, float pitch);
    virtual float FUN_0055108f(EEComplexUnit *unit, float velocity);
};

#endif
