// EEUCBasicPriest: what converts units.
#ifndef EE_EEUCBASICPRIEST_H
#define EE_EEUCBASICPRIEST_H

#include "EEUnitClass.h"

class EEUCBasicPriest : public EEUnitClass {
public:
    EEUCBasicPriest(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    S32 FUN_005ffeea(EEComplexUnit *unit);                          // the power it takes to convert something
    void FUN_005fff1b(EEComplexUnit *unit);                         // converts its target, each tick
    void FUN_006000c6(EEComplexUnit *unit, EEUnit *target);         // the target is converted
    virtual ~EEUCBasicPriest() {}
    virtual bool Slot10();
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00621605(EEPlayer *player);
    virtual void FUN_00623dff(EEPlayer *player);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_00600381(EEComplexUnit *unit, EEUnit *target, bool *);
#ifdef PORT
    virtual bool CanConvert(EEComplexUnit *unit, EEUnit *target, bool *isProtected)
    {
        return FUN_00600381(unit, target, isProtected);
    }
    virtual S32 GetPowerToConvert(EEComplexUnit *unit) { return FUN_005ffeea(unit); }
#endif
};

ASSERT_SIZE(EEUCBasicPriest, 0x628);

#endif
