// EERandomMap: makes a map by a script, with the plug-in that the script names (from its own messages, which
// begin with its name; docs/RANDOMMAP.md). Not decompiled yet: this is only what others need.
#ifndef EE_EERANDOMMAP_H
#define EE_EERANDOMMAP_H

#include "../common/RandomMap.h"
#include "../common/StaticAssert.h"
#include "../common/Types.h"
#include "../lle/FSFileSpec.h"
#include "../lle/UString.h"
#include "../lle/UWideString.h"

#include <vector>

class EEGameOptions;
class EEMap;
class EEPlayer;
class GE3DPoint;
class PIMModule;

const U32 kPluginRandomMap = 'rmap';            // (our name)

// A script for random maps (our names)
struct EERandomMapGenerator {
    UWideString mFile;                          // 0  the script's name, without its extension
    UWideString mName;                          // 14 what the player reads
    UString mPlugin;                            // 28 the name of the plug-in that makes its maps
};

ASSERT_SIZE(EERandomMapGenerator, 0x38);

class EERandomMap {
public:
    EERandomMap(PIMModule *module, const EEGameOptions &options, const std::vector<EEPlayer *> &players);
    virtual ~EERandomMap();

    S32 CreateRandomMap(U32 ownPlace, U32 generator, U32 seed, EEMap *map, GE3DPoint &location);

    static S32 FUN_0066f8c3();                              // forgets the generators
    static S32 Initialize(const FSFileSpec &directory);     // looks for the plug-ins and the scripts

    RandomMap mMap;                             // 4   what the plug-in works on
    void *mFunctions[11];                       // 3d4 the plug-in's
    PIMModule *mModule;                         // 400
    EEMap *mGameMap;                            // 404
    const std::vector<EEPlayer *> *mPlayers;    // 408
    const EEGameOptions *mOptions;              // 40c

    static std::vector<EERandomMapGenerator> sRandomMapGenerators;     // (the original's name, from a condition)
    static FSFileSpec DAT_00943538;             // where the plug-ins are
};

ASSERT_SIZE(EERandomMap, 0x410);

bool FUN_0066b631(RandomMap &map, EEMap *gameMap);          // whether all players are on dry land, and apart
// makes the map by a script: up to ten times, until it's valid. Tells where to look first
S32 FUN_0066d402(const EEGameOptions &options, const std::vector<EEPlayer *> &players, U32 ownPlace,
                 const UWideString &script, U32 seed, EEMap *map, GE3DPoint &location);

#endif
