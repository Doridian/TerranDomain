// EEUCNavalBuilding: a building in the water (class type 21).
#ifndef EE_EEUCNAVALBUILDING_H
#define EE_EEUCNAVALBUILDING_H

#include "EEUCBuilding.h"
#include "EEPhysicsModel.h"

class EEUCNavalBuilding : public EEUCBuilding {
public:
#ifdef PORT
    EEUCNavalBuilding(DbObjectRow &row, EEPhysicsModel *model = EEPhysicsModel::Get(kPhysicsModelNaval))
        : EEUCBuilding(row, model)
    {
    }
#else
    EEUCNavalBuilding(DbObjectRow &row) : EEUCBuilding(row, EEPhysicsModel::Get(kPhysicsModelNaval)) {}
#endif
    virtual void FUN_00608392(GE3DPoint &point);
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after);
    virtual bool Slot54();
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual bool FUN_006213d8(EEComplexUnit *unit, float distance);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_00600a5c(EEComplexUnit *unit);
    virtual bool FUN_00606b3a(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCNavalBuilding, 0x628);

#endif
