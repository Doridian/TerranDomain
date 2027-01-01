// The random map's script (`.rmv`): a line is a keyword and its arguments in
// parentheses, or a directive as C's preprocessor has them. docs/RANDOMMAP.md.
#ifndef RMAP_SCRIPT_H
#define RMAP_SCRIPT_H

#include <map>
#include <vector>

#include "../common/RandomMap.h"

// the first numbers are the original's, the names the script's
enum RandomMapKeywordId {
    kKeywordDefine = 10,
    kKeywordIf = 11,
    kKeywordElif = 12,
    kKeywordElse = 13,
    kKeywordEndif = 14,
    kKeywordInclude = 15,
    kKeywordMaxIntElevation = 100,
    kKeywordMinIntElevation = 101,
    kKeywordInitialElevation = 102,
    kKeywordFlatElevation = 103,
    kKeywordElevationScale = 104,
    kKeywordHeightMapChaos = 105,
    kKeywordHeightMapSmoothness = 106,
    kKeywordPercentLand = 200,
    kKeywordLandElevationThreshold = 201,
    kKeywordWaterBorder = 202,
    kKeywordRiverWidth = 203,
    kKeywordCoastalToDeeperWaterPercentage = 204,
    kKeywordTeamGrowth = 205,
    kKeywordShallowsWidth = 206,
    kKeywordMaxShallowConnectionsPerPlayer = 207,
    kKeywordGenerateShallows = 208,
    kKeywordShallowsElevation = 209,
    kKeywordLandfillPercentage = 210,
#ifdef PORT
    kKeywordIsSpaceMap = 211,               // The Art of Conquest's
    kKeywordNumMoons = 212,
    kKeywordMoonSize = 213,
    kKeywordMoonResources = 214,
    kKeywordNumPlanets = 215,               // ours
#endif
    kKeywordPlayerInnerRadius = 300,
    kKeywordPlayerOuterRadius = 301,
    kKeywordPlayerPercentFlat = 303,
    kKeywordPlayerTreePercentage = 304,
    kKeywordPlayerFlatChaos = 305,
    kKeywordPlayerFlatClumps = 306,
    kKeywordPlayerLandChaos = 307,
    kKeywordPlayerLandClumps = 308,
    kKeywordMaxAngleBetweenTeamMembers = 309,
    kKeywordOuterPushFromMapCenter = 310,
    kKeywordInnerPushFromMapCenter = 311,
    kKeywordMinimumStartPositionToMapEdge = 312,
    kKeywordNeutralInnerRadius = 400,
    kKeywordNeutralOuterRadius = 401,
    kKeywordNumOuterNeutrals = 500,
    kKeywordOuterNeutralPercentLand = 501,
    kKeywordOuterNeutralPercentFlat = 502,
    kKeywordOuterNeutralTreePercentage = 503,
    kKeywordOuterNeutralLandChaos = 504,
    kKeywordOuterNeutralLandClumps = 505,
    kKeywordOuterNeutralFlatChaos = 506,
    kKeywordOuterNeutralFlatClumps = 507,
    kKeywordNumInnerNeutrals = 600,
    kKeywordInnerNeutralPercentLand = 601,
    kKeywordInnerNeutralPercentFlat = 602,
    kKeywordInnerNeutralTreePercentage = 603,
    kKeywordInnerNeutralLandChaos = 604,
    kKeywordInnerNeutralLandClumps = 605,
    kKeywordInnerNeutralFlatChaos = 606,
    kKeywordInnerNeutralFlatClumps = 607,
    kKeywordForestFreeRadius = 700,
    kKeywordForestsPerPlayer = 701,
    kKeywordForestChaosLevel = 702,
    kKeywordMaxClumpsPerForest = 703,
    kKeywordMaxTreeLoopCount = 704,
    kKeywordMaximumTreesPerClump = 705,
    kKeywordDefineForest = 706,
    kKeywordAvailableForests = 707,
    kKeywordResourcePerPlayer = 800,
    kKeywordResourcePerNeutralLand = 801,
    kKeywordMaxResourceElevation = 802,
    kKeywordResourceToEdgeDistance = 803,
    kKeywordResourceToWaterDistance = 804,
    kKeywordAvailableAnimals = 805,
    kKeywordResourcePlacementLimit = 806,
    kKeywordDefineHerd = 807,
    kKeywordDefineRandomHerdSet = 808,
    kKeywordHerdPerPlayer = 809,
    kKeywordHerdPerNeutral = 810,
    kKeywordRandomHerdPerPlayer = 811,
    kKeywordRandomHerdPerNeutral = 812,
    kKeywordMaxTreeElevation = 813,
    kKeywordResourceSeperation = 814,
    kKeywordResourceTerrainTexture = 815,
    kKeywordPlaceResourceInRing = 816,
    kKeywordPlaceUnit = 900,
    kKeywordPlaceWall = 901,
    kKeywordPlaceWorldUnit = 902,
    kKeywordPlaceUnitInRing = 903,
    kKeywordPlaceWorldUnitInRing = 904,
    kKeywordTerrainRegion = 1000,
    kKeywordTerrainChaos = 1001,
    kKeywordCliffTexture = 1002,
    kKeywordDeclareRandomMapTerrain = 1003,
    kKeywordRandomMapTerrainRange = 1004,
    kKeywordConvergentSampleSize = 1100,
    kKeywordConvergentThreshold = 1101,
    kKeywordMaxLoopCount = 1102,
    kKeywordMaxIterationsClumpGrowth = 1103,
    kKeywordUseMapGenerator = 1104,
    kKeywordMapCharacteristics = 1105,
    kKeywordStringTableID = 1106,
    kKeywordFilterHeightMap = 10000,
    kKeywordTestingLandDistribution = 10001,
    kFirstUserKeyword = 100001
};

enum RandomMapArguments {
    kNoArguments = 0,
    kIntegers = 100,
    kFloats = 101
};

enum RandomMapFunction {
    kFunctionBetween = 100,
    kFunctionOneOf = 101,
    kFunctionAnd = 200,
    kFunctionOr = 203,
    kFunctionXor = 204,
    kFunctionNot = 205,
    kFunctionEqual = 206,
    kFunctionNotEqual = 207,
    kFunctionLess = 208,
    kFunctionLessEqual = 209,
    kFunctionGreater = 210,
    kFunctionGreaterEqual = 211,
    kFunctionPercent = 212,
    kFunctionDefined = 1000,
    kFunctionNotDefined = 1001,
    kFirstUserFunction = 100000
};

struct RandomMapKeyword {
    S32 id;
    S32 arguments;
};

typedef std::vector<UString> Words;

S32 FUN_1000c268(RandomMap &map, const UString &name);  // SetRandomMapValues: all of it

void FUN_1000c6d0();                                    // the keywords' table
void FUN_1000d398(const UString &name, S32 id, S32 arguments);
U32 FUN_1000fece(const UString &name);                  // a keyword's id, or 0
U32 FUN_1000ff26(const UString &name);                  // what its arguments are

// What stands for something else. Defining a name again changes nothing.
void FUN_1000d40c(RandomMap &map);                      // the ones there are from the start
void FUN_1000dbb8(const UString &name, const UString &value);
S32 FUN_1000bb9a(const UString &name, UString &value);  // 0, or 3 when there is none
void FUN_1000ba58(Words &words, Words &replaced);       // all but a directive in front

void FUN_1000dc2c();                                    // the functions' table
void FUN_1000de19(const UString &name, S32 id);
U32 FUN_1000c138(const UString &name);                  // a function's id, or 0

void FUN_1000ff4d(RandomMap &map);                      // the defaults
void FUN_1000de77(RandomMap &map, const UString &name); // a file, its lines one by one
void FUN_1000dfb6(RandomMap &map, const UString &line);
S32 FUN_1000fb67(RandomMap &map, const UString &text);  // a condition

// The arguments' values. A value is an integer or float, as type says.
void FUN_1000b94e(RandomMap &map, const UString &text, std::vector<U32> &values);
void FUN_1000c15f(RandomMap &map, const UString &text, std::vector<float> &values);
void FUN_1000baed(const UString &text, S32 type, void *value, U32 size);        // a number
void FUN_1000bbce(RandomMap &map, const UString &text, S32 type, void *value, U32 size);    // a function

#endif
