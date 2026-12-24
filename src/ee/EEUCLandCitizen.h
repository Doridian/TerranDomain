// EEUCLandCitizen: a citizen (class type 6).
#ifndef EE_EEUCLANDCITIZEN_H
#define EE_EEUCLANDCITIZEN_H

#include "EEUCBasicCitizen.h"
#include "EEPhysicsModel.h"

class EEUCLandCitizen : public EEUCBasicCitizen {
public:
    EEUCLandCitizen(DbObjectRow &row) : EEUCBasicCitizen(row, EEPhysicsModel::Get(kPhysicsModelLand)) {}
    virtual void FUN_00604e69(EEComplexUnit *unit);
};

ASSERT_SIZE(EEUCLandCitizen, 0x628);

#endif
