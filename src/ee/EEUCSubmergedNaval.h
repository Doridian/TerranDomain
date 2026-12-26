// EEUCSubmergedNaval: a submarine (class type 10).
#ifndef EE_EEUCSUBMERGEDNAVAL_H
#define EE_EEUCSUBMERGEDNAVAL_H

#include "EEUnitClass.h"

class EEUCSubmergedNaval : public EEUnitClass {
public:
    EEUCSubmergedNaval(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    virtual ~EEUCSubmergedNaval() {}
    virtual void FUN_00608392(GE3DPoint &point);
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y);
    virtual void FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool);
    virtual bool Slot10();
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after);
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual bool FUN_006213d8(EEComplexUnit *unit, float distance);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual S32 FUN_0062462b(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCSubmergedNaval, 0x628);

#endif
