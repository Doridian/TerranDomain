// EEUCNavalCitizen: a boat that gathers (class type 22).
#ifndef EE_EEUCNAVALCITIZEN_H
#define EE_EEUCNAVALCITIZEN_H

#include "EEUCBasicCitizen.h"
#include "EEPhysicsModel.h"

class EEUCNavalCitizen : public EEUCBasicCitizen {
public:
    EEUCNavalCitizen(DbObjectRow &row) : EEUCBasicCitizen(row, EEPhysicsModel::Get(kPhysicsModelNaval)) {}
    virtual void FUN_00608392(GE3DPoint &point);
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y);
    virtual void FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCNavalCitizen, 0x628);

#endif
