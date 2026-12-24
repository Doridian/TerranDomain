// EEUCAmbient: a simple unit that is only looked at (class type 0).
#ifndef EE_EEUCAMBIENT_H
#define EE_EEUCAMBIENT_H

#include "EEUnitClass.h"

class EEUCAmbient : public EEUnitClass {
public:
    EEUCAmbient(DbObjectRow &row) : EEUnitClass(0, row, NULL) {}
    virtual ~EEUCAmbient() {}
    virtual void FUN_00608392(GE3DPoint &point);
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y);
    virtual bool FUN_0062646d();
    virtual bool FUN_00626487(EEUnit *unit);
    virtual void FUN_006211d7(EEUnit *unit);
    virtual void FUN_00621259(EEUnit *unit);
    virtual void FUN_006225d3(EEUnit *unit);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCAmbient, 0x628);

#endif
