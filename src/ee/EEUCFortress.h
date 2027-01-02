// EEUCFortress: a building that units garrison (class type 29).
#ifndef EE_EEUCFORTRESS_H
#define EE_EEUCFORTRESS_H

#include "EEUCLandTransport.h"
#include "EEPhysicsModel.h"

class EEUCFortress : public EEUCLandTransport {
public:
    EEUCFortress(DbObjectRow &row) : EEUCLandTransport(row, kPhysicsModelBuilding) {}
    virtual void Slot14(EEUnit *container, EEUnit *unit);
    virtual void FUN_00601e22(EEUnit *container, EEUnit *unit);
    virtual void Slot1c(EEUnit *container, EEUnit *unit);
    virtual bool Slot54();
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_006211ec(EEUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual void FUN_00622544(EEUnit *unit);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual void FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt);
    virtual void FUN_00608e52(EEUnit *container, const U2DPoint<S32> *toward, U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt, U2DPoint<S32> *place);
    virtual S32 FUN_006264e7();
    virtual bool FUN_00601e40(EEUnit *container, EEUnit *unit);
    virtual bool FUN_0060a15b(EEUnit *container, U32 x, U32 y);
#ifdef PORT
    virtual void FUN_0060a2ed(EEComplexUnit *container, S32 x, S32 y);
#endif
};

ASSERT_SIZE(EEUCFortress, 0x628);

#endif
