// EEUCTorpedo: a torpedo (class type 20).
#ifndef EE_EEUCTORPEDO_H
#define EE_EEUCTORPEDO_H

#include "EEUCMissile.h"

class EEUCTorpedo : public EEUCMissile {
public:
    EEUCTorpedo(DbObjectRow &row) : EEUCMissile(row) {}
    virtual bool FUN_0061b677(EEComplexUnit *unit, S32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
    virtual bool FUN_00605c01(EEComplexUnit *unit);
    virtual bool FUN_00605e0c(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCTorpedo, 0x628);

#endif
