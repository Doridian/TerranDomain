// EEUCLandPriest: a priest (class type 13).
#ifndef EE_EEUCLANDPRIEST_H
#define EE_EEUCLANDPRIEST_H

#include "EEUCBasicPriest.h"
#include "EEPhysicsModel.h"

class EEUCLandPriest : public EEUCBasicPriest {
public:
    EEUCLandPriest(DbObjectRow &row);
    virtual void FUN_0061e737(EEUnit *unit, EESoundObject *sound, float *volume, float *pan, float *pitch);
    virtual S32 FUN_00605692();
    virtual void FUN_0062113b(EEComplexUnit *unit);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCLandPriest, 0x628);

#endif
