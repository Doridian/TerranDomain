// Functions about units that belong to no class, ee:00630944 to 00632a8b.
// Their file's name isn't known.
#ifndef EE_UNITFUNCTIONS_H
#define EE_UNITFUNCTIONS_H

#include "../common/Types.h"

class EEPlayer;
class EEUnit;
class EEUnitClass;

bool FUN_00631a09(EEUnitClass *unitClass);                  // whether it is one that others go after when hit
bool FUN_00631a70(EEUnit *unit, EEPlayer *player);          // whether it is hidden from the player

#endif
