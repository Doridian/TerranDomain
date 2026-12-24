// EEPhysicsModel: how one kind of unit moves; one object of each subclass
// serves every unit. It isn't decompiled yet: this is only what the unit
// classes need of it.
#ifndef EE_EEPHYSICSMODEL_H
#define EE_EEPHYSICSMODEL_H

#include "../common/Types.h"

// where each subclass's object is
enum {
    kPhysicsModelLand,
    kPhysicsModelAirplane,
    kPhysicsModelHelicopter,
    kPhysicsModelHovercraft,
    kPhysicsModelNaval,
    kPhysicsModelSubmergedNaval,
    kPhysicsModelProjectile,
    kPhysicsModelMissile,
    kPhysicsModelBuilding,
    kPhysicsModelSeaAnimal,
    kPhysicsModelAirAnimal,
    kPhysicsModelCount
};

class EEPhysicsModel {
public:
    static EEPhysicsModel *Get(S32 model) { return DAT_00919bd0[model]; }

    static EEPhysicsModel *DAT_00919bd0[kPhysicsModelCount];
};

#endif
