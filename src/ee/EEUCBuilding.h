// EEUCBuilding: a building (class type 2, 19).
#ifndef EE_EEUCBUILDING_H
#define EE_EEUCBUILDING_H

#include "EEUnitClass.h"

class EEUCBuilding : public EEUnitClass {
public:
    EEUCBuilding(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    virtual ~EEUCBuilding() {}
    virtual void FUN_00608392(GE3DPoint &point);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool, bool);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool, bool);
    virtual void FUN_00620a1c(EEUnit *unit, std::vector<U2DPoint<S32> > *tiles, S32 distance, bool add);
    virtual bool Slot48();
    virtual bool Slot54();
    virtual bool FUN_0062646d();
    virtual bool FUN_00626487(EEUnit *unit);
    virtual S32 FUN_006264c1();
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_006211ec(EEUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual void FUN_00622544(EEUnit *unit);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00621605(EEPlayer *player);
    virtual void FUN_00623dff(EEPlayer *player);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_00600a5c(EEComplexUnit *unit);

    S32 FUN_00600e64(S32 x, S32 y);                         // which way an airport's runway goes from there: to the middle of the map
};

ASSERT_SIZE(EEUCBuilding, 0x628);

#endif
