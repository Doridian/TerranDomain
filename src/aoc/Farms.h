// Robotic farms of The Art of Conquest: farms nobody has to work at, which are laid around a granary in
// place of the others once they're known.
#ifndef AOC_FARMS_H
#define AOC_FARMS_H

#include "../common/Types.h"

class EEPlayer;
class EEUnit;

// (all names are ours) Which farms a player's granary gets, as a dbobjects.index
U32 GetFarmClass(EEPlayer *player);

// How one of the nine places around a granary faces (the middle is the granary's own), and whether it's a corner
float GetFarmYaw(S32 place, bool &isCorner);
const S32 kAnimationFarmCorner = 11;

void TurnFarm(EEUnit *farm, S32 place);

#endif
