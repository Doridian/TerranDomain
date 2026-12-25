// Functions about units that belong to no class, ee:00630944 to 00632a8b.
// Their file's name isn't known.
#ifndef EE_UNITFUNCTIONS_H
#define EE_UNITFUNCTIONS_H

#include "../common/Types.h"

class EEPlayer;
class EEUnit;
class EEUnitClass;
class GE3DPoint;

bool FUN_00631a09(EEUnitClass *unitClass);                  // whether it is one that others go after when hit
bool FUN_00631a70(EEUnit *unit, EEPlayer *player);          // whether it is hidden from the player

// ee:0062d528, in another file: the way from one place to another, as a yaw
float FUN_0062d528(const GE3DPoint &from, const GE3DPoint &to);

bool FUN_0062d65d(EEComplexUnit *priest, EEComplexUnit *target);    // whether it can convert or heal it
bool FUN_00631b64(EEUnit *unit, EEPlayer *player, bool);    // whether the player sees it

#endif
