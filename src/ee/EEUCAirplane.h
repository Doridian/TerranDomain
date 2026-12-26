// EEUCAirplane: an airplane (class type 3).
#ifndef EE_EEUCAIRPLANE_H
#define EE_EEUCAIRPLANE_H

#include "EEUnitClass.h"

class EEUCAirplane : public EEUnitClass {
public:
    EEUCAirplane(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    virtual ~EEUCAirplane() {}
    virtual bool Slot10();
    virtual float FUN_00605655(EEComplexUnit *unit, GE3DPoint &point);
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual bool FUN_006213d8(EEComplexUnit *unit, float distance);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_0062462b(EEComplexUnit *unit);

    void FUN_005fb29a(EEComplexUnit *unit);         // the waypoints from the carrier's deck
};

ASSERT_SIZE(EEUCAirplane, 0x628);

#endif
