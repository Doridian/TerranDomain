// EEDoppelgangerManager: what players still see of buildings that have changed out
// of their sight. It isn't decompiled yet: this is only what units need of it.
#ifndef EE_EEDOPPELGANGERMANAGER_H
#define EE_EEDOPPELGANGERMANAGER_H

#include "../common/Types.h"

class EEDoppelganger;
class EEPlayer;
class EEUnit;
class RTSTile;

class EEDoppelgangerManager {
public:
    EEDoppelganger *FUN_0040e257(RTSTile *tile, EEUnit *unit, U32 player);  // a player's of a unit on a tile
    void FUN_0040e85e(RTSTile *tile, S32 x, S32 y, EEPlayer *player);
};

extern EEDoppelgangerManager DAT_00913b60;

#endif
