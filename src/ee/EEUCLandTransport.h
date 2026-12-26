// EEUCLandTransport: a transport on land (class type 16).
#ifndef EE_EEUCLANDTRANSPORT_H
#define EE_EEUCLANDTRANSPORT_H

#include "EEUCTransport.h"
#include "EEPhysicsModel.h"

class EEUCLandTransport : public EEUCTransport {
public:
    EEUCLandTransport(DbObjectRow &row, S32 model = kPhysicsModelLand) : EEUCTransport(row, model) {}
    virtual void FUN_006058a0(EEUnit *unit);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt);
    virtual bool FUN_00601e40(EEUnit *container, EEUnit *unit);
    virtual bool FUN_00609095(EEUnit *container, EEUnit *unit);
    virtual bool FUN_0060a15b(EEUnit *container, U32 x, U32 y);
    virtual bool FUN_0060a00f(EEComplexUnit *unit, EEComplexUnit *container, GE3DPoint &middle, GE3DPoint &location);  // where a unit goes to get in
    virtual void FUN_0060a2ed(EEComplexUnit *container, S32 x, S32 y);
};

ASSERT_SIZE(EEUCLandTransport, 0x628);

#endif
