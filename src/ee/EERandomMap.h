// EERandomMap: makes a map by a script, with the plug-in that the script names (from its own messages, which
// begin with its name; docs/RANDOMMAP.md), and puts what it made into the game's map.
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
class EETerrainTable;
class EEUnitClass;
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

    void CreateRandomMap(U32 ownPlace, U32 generator, U32 seed, EEMap *map, GE3DPoint &location);

    static S32 FUN_0066f8c3();                              // forgets the generators
    static S32 Initialize(const FSFileSpec &directory);     // looks for the plug-ins and the scripts

private:
    typedef S32 (*Step)(RandomMap &map);        // (these are our names, but the plug-in's functions have theirs)
    typedef S32 (*SetValues)(RandomMap &map, const UString &script);

    void FUN_0066b369();                        // finds the water, for the fish
    S32 FUN_0066b434();                         // all of it, step by step
    void FUN_0066b921();                        // the start units and walls
    void FUN_0066c616();                        // the teams: each player and its friends
    void CreateValidMap();
    void FUN_0066c8ea(EEUnitClass *unitClass, const GE2DPoint &from, const GE2DPoint &to, EEPlayer *player);    // a wall
    S32 FUN_0066cc8c();                         // smooths the heights, if the script wants it
    void FUN_0066cca2();                        // and where they're too steep, and the coast
    void FUN_0066dc35(U32 seed);                // what the script needs: seed, sizes and names
    void FUN_0066e07e();                        // the grids and rings
    void FUN_0066e482();                        // marks what's taken: start units, walls, cliffs
    void FUN_0066e88b(const GE2DPoint &from, const GE2DPoint &to);      // of a wall
    void FUN_0066ea64(U32 x, U32 y, EETerrainTable *terrain);           // one of a terrain's plants, perhaps
#ifdef PORT
    void ShapePlanets();
    float GetRegion(U32 x, U32 y, float value);
#endif
    void PaintTiles();
    void FUN_0066f0d5();                        // the resources, and their ground
    S32 FUN_0066f4a6(U32 generator, EEMap *map, U32 seed);
    void FUN_0066f521(U32 x, U32 y, float &sum, S32 &count, float &least, float &greatest);     // adds a height
    void FUN_0066f59d();                        // the ground's heights, and what's under water

public:
    RandomMap mMap;                             // 4   what the plug-in works on
    Step mCreateFlatMap;                        // 3d4 the plug-in's
    Step mCreateHeightMap;
    Step mCreateNeutralLandWaterMap;
    Step mCreatePlayerLandWaterMap;
    Step mCreateTrees;
    Step mFilterHeightMap;
    Step mGenerateNeutralPositions;
    Step mGeneratePlayerPositions;
    Step mGenerateResources;
    Step mGenerateShallows;
    SetValues mSetRandomMapValues;
    PIMModule *mModule;                         // 400
    EEMap *mGameMap;                            // 404
    const std::vector<EEPlayer *> *mPlayers;    // 408
    const EEGameOptions *mOptions;              // 40c

    static std::vector<EERandomMapGenerator> sRandomMapGenerators;     // (the original's name, from a condition)
    static FSFileSpec DAT_00943538;             // where the plug-ins are
};

ASSERT_SIZE(EERandomMap, 0x410);

bool FUN_0066b631(RandomMap &map, EEMap *gameMap);          // whether all players start on dry land (the
                                                            // first column of it), and apart
// makes the map by a script: up to eleven times, until it's valid. Tells where to look first
S32 FUN_0066d402(const EEGameOptions &options, const std::vector<EEPlayer *> &players, U32 ownPlace,
                 const UWideString &script, U32 seed, EEMap *map, GE3DPoint &location);

#endif
