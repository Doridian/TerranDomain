// EEUCBasicPriest: what converts units.
#ifndef EE_EEUCBASICPRIEST_H
#define EE_EEUCBASICPRIEST_H

#include "EEUnitClass.h"

class EEUCBasicPriest : public EEUnitClass {
public:
    EEUCBasicPriest(DbObjectRow &row, EEPhysicsModel *model) : EEUnitClass(1, row, model) {}
    virtual ~EEUCBasicPriest() {}
    virtual bool Slot10();
    virtual void FUN_0061ad41(EEComplexUnit *unit);
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00621605(EEPlayer *player);
    virtual void FUN_00623dff(EEPlayer *player);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_00600381(EEComplexUnit *unit, EEUnit *target, bool *);
};

ASSERT_SIZE(EEUCBasicPriest, 0x628);

#endif
