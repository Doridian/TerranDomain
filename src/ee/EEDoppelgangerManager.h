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
    bool FUN_0040e1b5(RTSTile *tile, EEUnit *unit, U32 player);             // whether the player sees one of the unit there
    void FUN_0040e41e(RTSTile *tile, EEPlayer *player);                     // the player sees the tile
    void FUN_0040e926(EEPlayer *player);                                    // the player is gone
    EEDoppelganger *FUN_0040e257(RTSTile *tile, EEUnit *unit, U32 player);  // a player's of a unit on a tile
    void FUN_0040e85e(RTSTile *tile, S32 x, S32 y, EEPlayer *player);
};

extern EEDoppelgangerManager DAT_00913b60;

#endif
