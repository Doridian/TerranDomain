// EEUCBasicCitizen: what citizens and fishing boats have in common.
#ifndef EE_EEUCBASICCITIZEN_H
#define EE_EEUCBASICCITIZEN_H

#include "../lle/GE2DPoint.h"
#include "EEUnitClass.h"

class RTSTile;

class EEUCBasicCitizen : public EEUnitClass {
public:
    EEUCBasicCitizen(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    // the next thing to gather from, or NULL
    EEUnit *FUN_005fef27(EEComplexUnit *unit, EEUnit *from, EEUnit *last, S32 range, U32 resource, std::vector<EEUnit *> &tried, bool);
    EEUnit *FUN_005ff50c(EEComplexUnit *unit, EEUnit *last, U32 resource, std::vector<EEUnit *> &tried);
    EEComplexUnit *FUN_005ff597(EEComplexUnit *unit, bool);         // the next building to store at, or NULL
    // finds where a building can stand near one, on its continent
    bool FUN_005fed5a(EEComplexUnit *unit, U32 unitClass, GE2DPoint &place);
    bool FUN_005ffe43(EEComplexUnit *unit, EEUnit *resource);       // whether there's room for the unit at it
    bool FUN_005fed5a(EEUnit *unit, U32 unitClass, GE2DPoint &place);       // the nearest place to build it at
    // where the unit goes to work at tiles
    void FUN_005ff7ef(EEComplexUnit *unit, S32 x, S32 y, S32 width, S32 height, GE3DPoint &location);
    bool FUN_005ffd43(RTSTile *tile);                               // whether something there is in the way
    virtual ~EEUCBasicCitizen() {}
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCBasicCitizen, 0x628);

#endif
