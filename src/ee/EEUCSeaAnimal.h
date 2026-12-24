// EEUCSeaAnimal: an animal in the sea (class type 27).
#ifndef EE_EEUCSEAANIMAL_H
#define EE_EEUCSEAANIMAL_H

#include "EEUCSubmergedNaval.h"
#include "EEPhysicsModel.h"

class EEUCSeaAnimal : public EEUCSubmergedNaval {
public:
    EEUCSeaAnimal(DbObjectRow &row) : EEUCSubmergedNaval(row, EEPhysicsModel::Get(kPhysicsModelSeaAnimal)) {}
    virtual void FUN_00608392(GE3DPoint &point);
    virtual void FUN_0060839e(GE3DPoint &point, U32 *x, U32 *y);
    virtual void FUN_006070b8(EEUnit *unit, std::vector<GE3DPoint> *path, bool);
    virtual void FUN_00604e69(EEComplexUnit *unit);
    virtual void FUN_00606844(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCSeaAnimal, 0x628);

#endif
