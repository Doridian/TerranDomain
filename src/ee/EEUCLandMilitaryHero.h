// EEUCLandMilitaryHero: a military hero (class type 23).
#ifndef EE_EEUCLANDMILITARYHERO_H
#define EE_EEUCLANDMILITARYHERO_H

#include "EEUCLand.h"

class EEUCLandMilitaryHero : public EEUCLand {
public:
    EEUCLandMilitaryHero(DbObjectRow &row) : EEUCLand(row) {}
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCLandMilitaryHero, 0x628);

#endif
