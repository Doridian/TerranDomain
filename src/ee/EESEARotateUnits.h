// EESEARotateUnits: the selected units of the scenario editor turn (from RTTI).
#ifndef EE_EESEAROTATEUNITS_H
#define EE_EESEAROTATEUNITS_H

#include "../common/StaticAssert.h"
#include "EEAction.h"

class EESEARotateUnits : public EEAction {
public:
    virtual void FUN_0040164c();
    virtual void FUN_0056278e() {}

    void FUN_0059a6dc(float yaw);                   // posts itself

private:
    float mYaw;                     // c  (our name)
};

ASSERT_SIZE(EESEARotateUnits, 0x10);

#endif
