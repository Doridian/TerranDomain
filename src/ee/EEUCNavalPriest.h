// EEUCNavalPriest: a priest at sea (class type 14).
#ifndef EE_EEUCNAVALPRIEST_H
#define EE_EEUCNAVALPRIEST_H

#include "EEUCBasicPriest.h"
#include "EEPhysicsModel.h"

class EEUCNavalPriest : public EEUCBasicPriest {
public:
    EEUCNavalPriest(DbObjectRow &row);
    virtual void FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool);
    virtual EEUnit *FUN_0061ed60(S32 x, S32 y, U32 player, bool isPreloading, EEUnit *after);
    virtual EEUnit *FUN_0061eb9d(const GETransformation &transformation, U32 player, bool isPreloading, EEUnit *after);
    virtual S32 FUN_0061b677(EEComplexUnit *unit, U32 trigger);
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCNavalPriest, 0x628);

#endif
