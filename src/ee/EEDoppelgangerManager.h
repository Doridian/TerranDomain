// EEDoppelgangerManager: what players still see of buildings, trees and
// deposits on tiles that they don't see any more. A tile that a player's last
// unit leaves is remembered: each unit on it that stays where it is gets an
// EEDoppelganger, in the list of every tile it stands on. When a player sees the
// tile again those are gone. This makes, keeps and deletes them.
#ifndef EE_EEDOPPELGANGERMANAGER_H
#define EE_EEDOPPELGANGERMANAGER_H

#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/UMemoryPool.h"
#include "EEComplexDoppelganger.h"
#include "EEDoppelganger.h"

#include <vector>

class EEPlayer;
class EEUnit;
class FSFile;
class RTSTile;

class EEDoppelgangerManager {
public:
    EEDoppelgangerManager();
    virtual ~EEDoppelgangerManager();

    void FUN_0040dfcc();                                                    // frees the pools, as a game ends
    EEDoppelganger *FUN_0040dff9(U32 major, U32 minor, FSFile *file);       // loads one: NULL if it was dropped
    void FUN_0040e14f(EEDoppelganger *doppelganger);                        // deletes one
    bool FUN_0040e1b5(RTSTile *tile, EEUnit *unit, U32 player);             // whether a player remembers the unit there
    bool GetIsRemembered(EEUnit *unit, U32 player);
    bool FUN_0040e218(RTSTile *tile, EEUnit *unit);                         // whether anybody does
    EEDoppelganger *FUN_0040e257(RTSTile *tile, EEUnit *unit, U32 player);  // a player's of a unit on a tile
    // puts it into the lists of its tiles; an airport's of those of its runway, too
    void FUN_0040e2ab(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport);
    void FUN_0040e41e(RTSTile *tile, EEPlayer *player);                     // the player doesn't see the tile any more
    void FUN_0040e70f(EEUnit *unit);                                        // a unit's own player remembers it, if he doesn't see it
    EEDoppelganger *FUN_0040e842(bool isComplex);                           // makes one
    void FUN_0040e85e(RTSTile *tile, S32 x, S32 y, EEPlayer *player);       // forgets all that a player remembers there
    void FUN_0040e926(EEPlayer *player);                                    // a player is gone: all of his, and all of his units
    void FUN_0040ea69(EEDoppelganger *doppelganger, S32 x, S32 y, bool isAirport);  // out of the lists of its tiles
    void FUN_0040ebdc(U32 itemsPerChunk, U32 maximumChunks);                // the pools' sizes
    void FUN_0040ebf1(U32 itemsPerChunk, U32 maximumChunks);

    UMemoryPool<EEDoppelganger> mPool;                  // 4
    UMemoryPool<EEComplexDoppelganger> mComplexPool;    // 3c
};

ASSERT_SIZE(EEDoppelgangerManager, 0x74);

extern EEDoppelgangerManager DAT_00913b60;
extern std::vector<FSRestorable *> DAT_00917a38;        // what was loaded and has to find its pointers

#endif
