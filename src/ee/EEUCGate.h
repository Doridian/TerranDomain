// EEUCGate: a gate (class type 25).
#ifndef EE_EEUCGATE_H
#define EE_EEUCGATE_H

#include "EEUCBuilding.h"
#include "EEPhysicsModel.h"

class EEUCGate : public EEUCBuilding {
public:
    EEUCGate(DbObjectRow &row) : EEUCBuilding(row, EEPhysicsModel::Get(kPhysicsModelBuilding)) {}
    bool FUN_00414bea(EEComplexUnit *unit);                 // whether it stays open
    EEComplexUnit *FUN_006030ea(EEComplexUnit *unit);       // the last part but one
    EEComplexUnit *FUN_0060310e(EEComplexUnit *unit);       // the last part of a gate
    EEComplexUnit *FUN_006030fc(EEComplexUnit *unit);
    EEComplexUnit *FUN_00603123(EEComplexUnit *unit);
    virtual void FUN_00601fc5(EEUnit *gate, EEUnit *unit);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool, bool);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool, bool);
    virtual void FUN_00620a1c(EEUnit *unit, std::vector<U2DPoint<S32> > *tiles, S32 distance, bool add);
    virtual bool FUN_00602d37(EEUnit *unit);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCGate, 0x628);

#endif
