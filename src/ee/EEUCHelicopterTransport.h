// EEUCHelicopterTransport: a transport in the air (class type 17).
#ifndef EE_EEUCHELICOPTERTRANSPORT_H
#define EE_EEUCHELICOPTERTRANSPORT_H

#include "EEUCTransport.h"
#include "EEPhysicsModel.h"

class EEUCHelicopterTransport : public EEUCTransport {
public:
    EEUCHelicopterTransport(DbObjectRow &row) : EEUCTransport(row, kPhysicsModelHelicopter) {}
    virtual bool Slot10();
    virtual float FUN_00605655(EEComplexUnit *unit, GE3DPoint &point);
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual void FUN_0062462b(EEComplexUnit *unit);
    virtual void FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt);
    virtual bool FUN_00601e40(EEUnit *container, EEUnit *unit);
    virtual bool FUN_0060a15b(EEUnit *container, U32 x, U32 y);
    virtual void FUN_0060a00f(EEComplexUnit *unit, EEComplexUnit *container, GE3DPoint &middle, GE3DPoint &location);  // where a unit goes to get in
};

ASSERT_SIZE(EEUCHelicopterTransport, 0x628);

#endif
