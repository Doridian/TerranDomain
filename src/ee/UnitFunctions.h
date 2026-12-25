// Functions about units that belong to no class, ee:00630944 to 00632a8b.
// Their file's name isn't known.
#ifndef EE_UNITFUNCTIONS_H
#define EE_UNITFUNCTIONS_H

#include "../common/Types.h"
#include "../lle/U2DPoint.h"

class EEComplexUnit;
class EEPlayer;
class EEUnit;
class EEUnitClass;
class GE3DPoint;

bool EEUUGetIsUnitClassTargetable(EEUnitClass *unitClass);                  // whether it is one that others go after when hit
bool FUN_00631a70(EEUnit *unit, EEPlayer *player);          // whether it is hidden from the player
bool FUN_00631b64(EEUnit *unit, EEPlayer *player, bool);    // whether the player sees it
EEComplexUnit *FUN_006311a8(EEUnit *unit, EEComplexUnit *part);     // the nearest to the unit of the parts of a gate
void FUN_0062c963(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // where to fire at it from, if it moves
void FUN_0062cf6a(EEComplexUnit *unit, EEUnit *target, GE3DPoint &location);    // the same if it doesn't
bool FUN_0062d696(EEComplexUnit *unit, EEComplexUnit *target, U2DPoint<S32> &tile);
bool FUN_0062f730(EEComplexUnit *unit);                     // whether there's an enemy near that it sees
bool FUN_00637f5a(EEComplexUnit *unit, EEUnit *target, S32 *, S32 *, S32 *);

// ee:0062d528, in another file: the way from one place to another, as a yaw
float FUN_0062d528(const GE3DPoint &from, const GE3DPoint &to);

bool FUN_0062d65d(EEComplexUnit *priest, EEComplexUnit *target);    // whether it can convert or heal it
bool FUN_00631b64(EEUnit *unit, EEPlayer *player, bool);    // whether the player sees it

#endif
