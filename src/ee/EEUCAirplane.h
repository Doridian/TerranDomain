// EEUCAirplane: an airplane (class type 3).
#ifndef EE_EEUCAIRPLANE_H
#define EE_EEUCAIRPLANE_H

#include "EEUnitClass.h"

class EEUCAirplane : public EEUnitClass {
public:
    EEUCAirplane(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    virtual ~EEUCAirplane() {}
    virtual bool Slot10();
    virtual KEPT FUN_00605655(EEComplexUnit *unit, GE3DPoint &point);
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual bool FUN_006213d8(EEComplexUnit *unit, float distance);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
#ifdef PORT
    virtual void FUN_00606844(EEComplexUnit *unit);
#endif
    virtual S32 FUN_0062462b(EEComplexUnit *unit);

    bool FUN_005fa38d(EEComplexUnit *unit);         // the waypoints of a takeoff from where it stands
    void FUN_005fb29a(EEComplexUnit *unit);         // the waypoints from the carrier's deck
    void FUN_005fb8e7(const GE3DPoint &from, EEComplexUnit *unit);              // those to where its order leads
    void FUN_005fbac2(const GE3DPoint &point, float &ground);                   // the ground or sea there
    S32 FUN_005fbb59(EEComplexUnit *unit, GE3DPoint &waypoint, float &rise);    // its next waypoint: 7 without one
    bool FUN_005fc749(EEComplexUnit *unit);         // whether a bomb dropped now hits
    void FUN_005fcaa8(EEComplexUnit *unit, bool isNew);     // the waypoints to a carrier's deck
    void FUN_005fcec6(EEComplexUnit *unit);         // it takes off from a carrier
    U32 FUN_005fd12f(EEComplexUnit *unit);          // its next physics order
    // the waypoints of a landing at an airport and of a takeoff, by how that stands: mUnknown26c 2, 0, 1, 3
    void FUN_005fd3d6(EEComplexUnit *unit);
    void FUN_005fd69d(EEComplexUnit *unit);
    void FUN_005fd966(EEComplexUnit *unit);
    void FUN_005fdc2e(EEComplexUnit *unit);
    void FUN_005fdef6(EEComplexUnit *unit);
    void FUN_005fdfb4(EEComplexUnit *unit);
    void FUN_005fe072(EEComplexUnit *unit);
    void FUN_005fe130(EEComplexUnit *unit);
    bool FUN_005fe1ee(EEComplexUnit *unit);         // whether the carrier has moved
};

ASSERT_SIZE(EEUCAirplane, 0x628);

#endif
