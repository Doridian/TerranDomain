// EEUCBuilding: a building (class type 2, 19).
#ifndef EE_EEUCBUILDING_H
#define EE_EEUCBUILDING_H

#include "EEUnitClass.h"

class EEUCBuilding : public EEUnitClass {
public:
    EEUCBuilding(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    bool FUN_00600c6c(EEComplexUnit *unit);             // a volcano takes aim: always true
    S32 FUN_00600e64(S32 x, S32 y);                     // to which side an airport faces there: 0, up, to 3
    S32 FUN_00600f4c(EEUnit *unit);                     // the same for one that is there
    EEUnit *FUN_00600f60(EEUnit *unit);                 // a building near it that can be aimed at
    void FUN_0060147b(EEComplexUnit *unit);             // lets the plane out that waits for it
    void FUN_00601c74(EEComplexUnit *unit);             // a tick of one that attacks
#ifdef PORT
    void FarmByItself(EEComplexUnit *unit);
#endif
    virtual ~EEUCBuilding() {}
    virtual void FUN_00608392(GE3DPoint &point);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after);
    virtual void FUN_00620a1c(EEUnit *unit, std::vector<U2DPoint<S32> > *tiles, bool isPastWalls, bool add);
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
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00621605(EEPlayer *player);
    virtual void FUN_00623dff(EEPlayer *player);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_00600a5c(EEComplexUnit *unit);

};

ASSERT_SIZE(EEUCBuilding, 0x628);

#endif
