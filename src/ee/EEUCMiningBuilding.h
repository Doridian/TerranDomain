// EEUCMiningBuilding: a building at a resource (class type 24).
#ifndef EE_EEUCMININGBUILDING_H
#define EE_EEUCMININGBUILDING_H

#include "EEUCBuilding.h"
#include "EEPhysicsModel.h"

class EEUCMiningBuilding : public EEUCBuilding {
public:
    EEUCMiningBuilding(DbObjectRow &row) : EEUCBuilding(row, EEPhysicsModel::Get(kPhysicsModelLand)) {}
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCMiningBuilding, 0x628);

#endif
