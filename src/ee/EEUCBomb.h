// EEUCBomb: a bomb (class type 11).
#ifndef EE_EEUCBOMB_H
#define EE_EEUCBOMB_H

#include "EEUCProjectile.h"

class EEUCBomb : public EEUCProjectile {
public:
    EEUCBomb(DbObjectRow &row) : EEUCProjectile(row) {}
    virtual bool FUN_00606109(EEComplexUnit *unit, const GE3DPoint &target);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCBomb, 0x628);

#endif
