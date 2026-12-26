// EEUCTransport: what carries units.
#ifndef EE_EEUCTRANSPORT_H
#define EE_EEUCTRANSPORT_H

#include "EEUnitClass.h"
#include "EEPhysicsModel.h"

class EEUCTransport : public EEUnitClass {
public:
    EEUCTransport(DbObjectRow &row, S32 model) : EEUnitClass(1, row, EEPhysicsModel::Get(model)) {}
    virtual ~EEUCTransport() {}
    bool FUN_006090ed(EEUnit *container, EEUnit *unit);         // whether the unit is near enough to get in
    bool FUN_006092f3(EEUnit *container, EEUnit *unit, const U2DPoint<S32> *containerAt, const U2DPoint<S32> *unitsAt,
                      const U2DPoint<S32> *place);              // whether the unit can get out there
    virtual bool FUN_006264ed();
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_006058a0(EEUnit *unit);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual S32 FUN_00608d6b(std::vector<EEUnit *> *units, U2DPoint<S32> near, U2DPoint<S32> *place);
    virtual void FUN_00608e30(std::vector<EEUnit *> *units, EEUnit *container, U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt);
    virtual void FUN_00608e52(EEUnit *container, const U2DPoint<S32> *near, U2DPoint<S32> *containerAt, U2DPoint<S32> *unitsAt, U2DPoint<S32> *place);
    virtual S32 FUN_006264e7();                                     // a string of Language.dll
    virtual bool FUN_00601e40(EEUnit *container, EEUnit *unit) = 0;
    virtual bool FUN_00609095(EEUnit *container, EEUnit *unit);
    virtual bool FUN_0060a15b(EEUnit *container, U32 x, U32 y);
    virtual void FUN_0060a00f(EEComplexUnit *unit, EEComplexUnit *container, GE3DPoint &middle, GE3DPoint &location);  // where a unit goes to get in
    virtual void FUN_0060a1fe(std::vector<EEComplexUnit *> *units, EEComplexUnit *container,
                              std::vector<EEComplexUnit *> *others);    // moves those that don't fit in to others
    virtual void FUN_0060a2ed(EEComplexUnit *container, U32, U32);
};

ASSERT_SIZE(EEUCTransport, 0x628);

#endif
