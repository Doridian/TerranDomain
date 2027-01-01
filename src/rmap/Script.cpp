#include "../common/Fixes.h"
#include "Script.h"
#ifdef PORT
#include "../../port/Planets.h"
#include <string>
#endif

#include <stdio.h>

#include "Resources.h"
#include "Rounding.h"

typedef std::map<UString, RandomMapKeyword> KeywordTable;
typedef std::map<UString, UString> MacroTable;
typedef std::map<UString, S32> FunctionTable;

// what an #if and its #elifs are at
enum ConditionState {
    kConditionWaiting = 0,      // none has been true yet
    kConditionActive = 1,
    kConditionDone = 2          // one has been, or a surrounding #if isn't active
};

static const float kDegree = 0.017453292f;

static std::vector<S32> gLines;         // for the messages; nothing fills them
static std::vector<UString> gFiles;
static std::vector<S32> gConditions;
static KeywordTable gKeywords;
static MacroTable gMacros;
static FunctionTable gFunctions;
static bool gIsPrintingErrors;          // never set, and neither are the next two
static void (*gUserKeyword)(RandomMap &map, U32 id, U32 arguments, std::vector<U32> &integers,
                            std::vector<float> &floats);
static void (*gUserFunction)(RandomMap &map, U32 id, Words &words, S32 type, void *value, U32 size);

static void PrintError(const char *message, const UString &text)
{
    if (gIsPrintingErrors)
        printf("%s(%d): %s: %s\n", (const char *)gFiles.back(), gLines.back(), message, (const char *)text);
}

// The arguments' values: what is in parentheses is the function in front's.
void FUN_1000b94e(RandomMap &map, const UString &text, std::vector<U32> &values)
{
    Words tokens;
    Words words;
    UString separators(" \t,");
    UString brackets("()");
    U32 value = 0xbaadf00d;

    values.clear();
    text.NestedTokenize(separators, brackets, tokens);
    FUN_1000ba58(tokens, words);
    for (U32 i = 0; i < words.size(); i++) {
        value = 0xbaadf00d;
        if (words[i].Find("(") == words[i].GetLength())
            FUN_1000baed(words[i], kIntegers, &value, sizeof value);
        else
            FUN_1000bbce(map, words[i], kIntegers, &value, sizeof value);
        values.push_back(value);
    }
}

void FUN_1000ba58(Words &words, Words &replaced)
{
    UString value;
    U32 count = words.size();

    replaced.clear();
    for (U32 i = 0; i < count; i++) {
        if (i == 0 && words[0][0] == '#')
            replaced.push_back(words[0]);
        else if (FUN_1000bb9a(words[i], value) == 0)
            replaced.push_back(value);
        else
            replaced.push_back(words[i]);
    }
}

void FUN_1000baed(const UString &text, S32 type, void *value, U32 size)
{
    switch (type) {
    case kIntegers:
        if (size == sizeof(S32) && sscanf(text, "%d", value) != 1) {
            PrintError("not an integer", text);
        }
        break;
    case kFloats:
        if (size == sizeof(float) && sscanf(text, "%f", value) != 1) {
            PrintError("not a float", text);
        }
        break;
    }
}

S32 FUN_1000bb9a(const UString &name, UString &value)
{
    MacroTable::iterator found = gMacros.find(name);

    if (found != gMacros.end()) {
        value = found->second;
        return 0;
    }
    return 3;
}

void FUN_1000bbce(RandomMap &map, const UString &text, S32 type, void *value, U32 size)
{
    std::vector<float> floats;
    std::vector<U32> integers;
    Words tokens;
    Words words;
    UString separators(" \t(),");

    text.Tokenize(separators, tokens);
    FUN_1000ba58(tokens, words);
    U32 function = FUN_1000c138(words[0]);
    if (function >= kFirstUserFunction) {
        if (gUserFunction != 0)
            gUserFunction(map, function, words, type, value, size);
        PrintError("a user defined function", words[0]);
    } else if (function == 0) {
        PrintError("an unknown function", words[0]);
    } else if (function == kFunctionBetween) {
        if (words.size() == 3) {
            if (type == kIntegers && size == sizeof(S32)) {
                S32 low;
                S32 high;
                FUN_1000baed(words[1], kIntegers, &low, sizeof low);
                FUN_1000baed(words[2], kIntegers, &high, sizeof high);
                *(S32 *)value = map.randomIntegers.Generate(low, high);
            } else if (type == kFloats && size == sizeof(float)) {
                float low;
                float high;
                FUN_1000baed(words[1], kFloats, &low, sizeof low);
                FUN_1000baed(words[2], kFloats, &high, sizeof high);
                *(float *)value = map.random.Generate(low, high);
            }
        } else {
            PrintError("wrong number of arguments", words[0]);
        }
    } else if (function == kFunctionOneOf) {
        if (words.size() > 1) {
            U32 i;
            if (type == kIntegers && size == sizeof(S32)) {
                S32 one;
                for (i = 1; i < words.size(); i++) {
                    FUN_1000baed(words[i], kIntegers, &one, sizeof one);
                    integers.push_back(one);
                }
                *(S32 *)value = integers[map.randomIntegers.Generate(0, integers.size() - 1)];
            } else if (type == kFloats && size == sizeof(float)) {
                float one;
                for (i = 1; i < words.size(); i++) {
                    FUN_1000baed(words[i], kFloats, &one, sizeof one);
                    floats.push_back(one);
                }
                *(float *)value = floats[map.randomIntegers.Generate(0, floats.size() - 1)];
            }
        } else {
            PrintError("wrong number of arguments", words[0]);
        }
    } else {
        PrintError("not a function for a value", words[0]);
    }
}

U32 FUN_1000c138(const UString &name)
{
    FunctionTable::iterator found = gFunctions.find(name);

    if (found != gFunctions.end())
        return found->second;
    return 0;
}

void FUN_1000c15f(RandomMap &map, const UString &text, std::vector<float> &values)
{
    Words tokens;
    Words words;
    UString separators(" \t,");
    UString brackets("()");
    float value = 0.0f;

    values.clear();
    text.NestedTokenize(separators, brackets, tokens);
    FUN_1000ba58(tokens, words);
    for (U32 i = 0; i < words.size(); i++) {
        value = (KEPT)(S32)0xbaadf00d;
        if (words[i].Find("(") == words[i].GetLength())
            FUN_1000baed(words[i], kFloats, &value, sizeof value);
        else
            FUN_1000bbce(map, words[i], kFloats, &value, sizeof value);
        values.push_back(value);
    }
}

S32 FUN_1000c268(RandomMap &map, const UString &name)
{
    float maxY = 0.0f;
    float minX = 0.0f;
    float minY = 0.0f;
    float maxX = 0.0f;
    U32 i;

    FUN_1001439b();
    FUN_1000c6d0();
    FUN_1000d40c(map);
    FUN_1000dc2c();
    FUN_1000ff4d(map);
    gConditions.clear();
    FUN_1000de77(map, name);

    // the elevations from units to 0 to 1
    KEPT unit = 1.0f / (map.maxIntElevation - map.minIntElevation);
    KEPT least = (KEPT)map.minIntElevation;
    map.elevationUnit = unit;
    map.flatElevation = (map.flatElevation - least) * unit;
    KEPT land = (map.landElevationThreshold - least) * unit;
    map.landElevationThreshold = land;
    map.initialElevation = (map.initialElevation - least) * unit;
    map.shallowsElevation = (map.shallowsElevation - least) * unit - 0.00001f;
    KEPT resources = (map.maxResourceElevation - least) * unit;
    map.maxResourceElevation = resources;
    if (resources < land)
        map.maxResourceElevation = land;
    KEPT trees = (map.maxTreeElevation - least) * unit;
    map.maxTreeElevation = trees;
    if (trees < (float)land)
        map.maxTreeElevation = land;

    if (map.numInnerNeutrals == 0)
        map.innerNeutralPercentLand = 0.0f;
    if (map.numOuterNeutrals == 0)
        map.outerNeutralPercentLand = 0.0f;
    if (map.resourceToEdgeDistance == 0)
        map.resourceToEdgeDistance = 1;

    // how far what the players start with reaches
    for (i = 0; i < map.startUnits.size(); i++) {
        const RandomMapUnit &start = map.startUnits[i];
        if (start.isInRing || start.isAbsolute)
            continue;
        KEPT fromX = start.x;
        float fromY = start.y;
        float toX = fromX;
        float toY = fromY;
        U32 size = map.units[start.unit].size;
        if (size > 1) {
            toX = (KEPT)size + fromX;
            toY = (KEPT)size + fromY;
        }
        if (fromX < minX)
            minX = fromX;
        if (toX > maxX)
            maxX = toX;
        if (fromY < minY)
            minY = fromY;
        if (toY > maxY)
            maxY = toY;
    }
    for (i = 0; i < map.walls.size(); i++) {
        const RandomMapWall &wall = map.walls[i];
        KEPT fromX = (KEPT)(wall.fromX < wall.toX ? wall.fromX : wall.toX);
        float toX = (KEPT)(wall.fromX < wall.toX ? wall.toX : wall.fromX);
        float fromY = (KEPT)(wall.fromY < wall.toY ? wall.fromY : wall.toY);
        float toY = (KEPT)(wall.fromY < wall.toY ? wall.toY : wall.fromY);
        if (fromX < minX)
            minX = fromX;
        else if (toX > maxX)
            maxX = toX;
        // the original's mistake: y's go to x's, too
#ifdef PORT
        if (IsFixed(kFixMapScriptsAreRead)) {
            if (fromY < minY)
                minY = fromY;
            if (toY > maxY)
                maxY = toY;
            continue;
        }
#endif
        if (fromY < minX)
            minX = fromY;
        else if (toY > maxX)
            maxX = toY;
    }
    map.start.SetTop(maxY);
    map.start.SetLeft(minX);
    map.start.SetBottom(minY);
    map.start.SetRight(maxX);

    // from the forests' ids to their indices
    for (std::vector<S32>::iterator forest = map.availableForests.begin(); forest != map.availableForests.end();) {
        for (i = 0; i < map.forests.size(); i++)
            if (map.forests[i].id == *forest) {
                *forest = i;
                break;
            }
        if (i >= map.forests.size())
            forest = map.availableForests.erase(forest);
        else
            ++forest;
    }
    return 0;
}

void FUN_1000c6d0()
{
    gKeywords.clear();
    FUN_1000d398("#define", kKeywordDefine, kNoArguments);
    FUN_1000d398("#if", kKeywordIf, kNoArguments);
    FUN_1000d398("#elif", kKeywordElif, kNoArguments);
    FUN_1000d398("#else", kKeywordElse, kNoArguments);
    FUN_1000d398("#endif", kKeywordEndif, kNoArguments);
    FUN_1000d398("#include", kKeywordInclude, kNoArguments);
    FUN_1000d398("MaxIntElevation", kKeywordMaxIntElevation, kIntegers);
    FUN_1000d398("MinIntElevation", kKeywordMinIntElevation, kIntegers);
    FUN_1000d398("InitialElevation", kKeywordInitialElevation, kIntegers);
    FUN_1000d398("FlatElevation", kKeywordFlatElevation, kIntegers);
    FUN_1000d398("ElevationScale", kKeywordElevationScale, kFloats);
    FUN_1000d398("HeightMapChaos", kKeywordHeightMapChaos, kFloats);
    FUN_1000d398("HeightMapSmoothness", kKeywordHeightMapSmoothness, kFloats);
    FUN_1000d398("PercentLand", kKeywordPercentLand, kFloats);
    FUN_1000d398("LandElevationThreshold", kKeywordLandElevationThreshold, kIntegers);
    FUN_1000d398("WaterBorder", kKeywordWaterBorder, kIntegers);
    FUN_1000d398("RiverWidth", kKeywordRiverWidth, kIntegers);
    FUN_1000d398("CoastalToDeeperWaterPercentage", kKeywordCoastalToDeeperWaterPercentage, kFloats);
    FUN_1000d398("TeamGrowth", kKeywordTeamGrowth, kIntegers);
    FUN_1000d398("LandfillPercentage", kKeywordLandfillPercentage, kFloats);
    FUN_1000d398("PlayerInnerRadius", kKeywordPlayerInnerRadius, kFloats);
    FUN_1000d398("PlayerOuterRadius", kKeywordPlayerOuterRadius, kFloats);
    FUN_1000d398("PlayerPercentFlat", kKeywordPlayerPercentFlat, kFloats);
    FUN_1000d398("PlayerTreePercentage", kKeywordPlayerTreePercentage, kFloats);
    FUN_1000d398("PlayerFlatChaos", kKeywordPlayerFlatChaos, kFloats);
    FUN_1000d398("PlayerFlatClumps", kKeywordPlayerFlatClumps, kIntegers);
    FUN_1000d398("PlayerLandChaos", kKeywordPlayerLandChaos, kFloats);
    FUN_1000d398("PlayerLandClumps", kKeywordPlayerLandClumps, kIntegers);
    FUN_1000d398("MaxAngleBetweenTeamMembers", kKeywordMaxAngleBetweenTeamMembers, kFloats);
    FUN_1000d398("NeutralInnerRadius", kKeywordNeutralInnerRadius, kFloats);
    FUN_1000d398("NeutralOuterRadius", kKeywordNeutralOuterRadius, kFloats);
    FUN_1000d398("NumOuterNeutrals", kKeywordNumOuterNeutrals, kIntegers);
    FUN_1000d398("OuterNeutralPercentLand", kKeywordOuterNeutralPercentLand, kFloats);
    FUN_1000d398("OuterNeutralPercentFlat", kKeywordOuterNeutralPercentFlat, kFloats);
    FUN_1000d398("OuterNeutralTreePercentage", kKeywordOuterNeutralTreePercentage, kFloats);
    FUN_1000d398("OuterNeutralLandChaos", kKeywordOuterNeutralLandChaos, kFloats);
    FUN_1000d398("OuterNeutralLandClumps", kKeywordOuterNeutralLandClumps, kIntegers);
    FUN_1000d398("OuterNeutralFlatChaos", kKeywordOuterNeutralFlatChaos, kFloats);
    FUN_1000d398("OuterNeutralFlatClumps", kKeywordOuterNeutralFlatClumps, kIntegers);
    FUN_1000d398("NumInnerNeutrals", kKeywordNumInnerNeutrals, kIntegers);
    FUN_1000d398("InnerNeutralPercentLand", kKeywordInnerNeutralPercentLand, kFloats);
    FUN_1000d398("InnerNeutralPercentFlat", kKeywordInnerNeutralPercentFlat, kFloats);
    FUN_1000d398("InnerNeutralTreePercentage", kKeywordInnerNeutralTreePercentage, kFloats);
    FUN_1000d398("InnerNeutralLandChaos", kKeywordInnerNeutralLandChaos, kFloats);
    FUN_1000d398("InnerNeutralLandClumps", kKeywordInnerNeutralLandClumps, kIntegers);
    FUN_1000d398("InnerNeutralFlatChaos", kKeywordInnerNeutralFlatChaos, kFloats);
    FUN_1000d398("InnerNeutralFlatClumps", kKeywordInnerNeutralFlatClumps, kIntegers);
    FUN_1000d398("ForestFreeRadius", kKeywordForestFreeRadius, kFloats);
    FUN_1000d398("ForestsPerPlayer", kKeywordForestsPerPlayer, kIntegers);
    FUN_1000d398("ForestChaosLevel", kKeywordForestChaosLevel, kFloats);
    FUN_1000d398("MaxClumpsPerForest", kKeywordMaxClumpsPerForest, kIntegers);
    FUN_1000d398("ResourceToEdgeDistance", kKeywordResourceToEdgeDistance, kIntegers);
    FUN_1000d398("ResourceToWaterDistance", kKeywordResourceToWaterDistance, kIntegers);
    FUN_1000d398("MaxTreeLoopCount", kKeywordMaxTreeLoopCount, kIntegers);
    FUN_1000d398("MaximumTreesPerClump", kKeywordMaximumTreesPerClump, kIntegers);
    FUN_1000d398("DefineForest", kKeywordDefineForest, kIntegers);
    FUN_1000d398("AvailableForests", kKeywordAvailableForests, kIntegers);
    FUN_1000d398("ResourcePerPlayer", kKeywordResourcePerPlayer, kIntegers);
    FUN_1000d398("ResourcePerNeutralLand", kKeywordResourcePerNeutralLand, kIntegers);
    FUN_1000d398("MaxResourceElevation", kKeywordMaxResourceElevation, kIntegers);
    FUN_1000d398("MaxTreeElevation", kKeywordMaxTreeElevation, kIntegers);
    FUN_1000d398("ResourcePlacementLimit", kKeywordResourcePlacementLimit, kIntegers);
    FUN_1000d398("ResourceSeperation", kKeywordResourceSeperation, kFloats);
    FUN_1000d398("ResourceTerrainTexture", kKeywordResourceTerrainTexture, kIntegers);
    FUN_1000d398("PlaceResourceInRing", kKeywordPlaceResourceInRing, kIntegers);
    FUN_1000d398("DefineHerd", kKeywordDefineHerd, kIntegers);
    FUN_1000d398("DefineRandomHerdSet", kKeywordDefineRandomHerdSet, kIntegers);
    FUN_1000d398("HerdPerPlayer", kKeywordHerdPerPlayer, kIntegers);
    FUN_1000d398("HerdPerNeutral", kKeywordHerdPerNeutral, kIntegers);
    FUN_1000d398("RandomHerdPerPlayer", kKeywordRandomHerdPerPlayer, kIntegers);
    FUN_1000d398("RandomHerdPerNeutral", kKeywordRandomHerdPerNeutral, kIntegers);
    FUN_1000d398("ConvergentSampleSize", kKeywordConvergentSampleSize, kFloats);
    FUN_1000d398("ConvergentThreshold", kKeywordConvergentThreshold, kFloats);
    FUN_1000d398("MaxLoopCount", kKeywordMaxLoopCount, kIntegers);
    FUN_1000d398("MaxIterationsClumpGrowth", kKeywordMaxIterationsClumpGrowth, kIntegers);
    FUN_1000d398("FilterHeightMap", kKeywordFilterHeightMap, kIntegers);
    FUN_1000d398("TestingLandDistribution", kKeywordTestingLandDistribution, kIntegers);
    FUN_1000d398("TerrainRegion", kKeywordTerrainRegion, kIntegers);
    FUN_1000d398("TerrainChaos", kKeywordTerrainChaos, kFloats);
    FUN_1000d398("CliffTexture", kKeywordCliffTexture, kIntegers);
    FUN_1000d398("DeclareRandomMapTerrain", kKeywordDeclareRandomMapTerrain, kIntegers);
    FUN_1000d398("RandomMapTerrainRange", kKeywordRandomMapTerrainRange, kIntegers);
    FUN_1000d398("PlaceUnit", kKeywordPlaceUnit, kFloats);
    FUN_1000d398("PlaceWall", kKeywordPlaceWall, kIntegers);
    FUN_1000d398("PlaceWorldUnit", kKeywordPlaceWorldUnit, kFloats);
    FUN_1000d398("PlaceUnitInRing", kKeywordPlaceUnitInRing, kFloats);
    FUN_1000d398("PlaceWorldUnitInRing", kKeywordPlaceWorldUnitInRing, kFloats);
    FUN_1000d398("UseMapGenerator", kKeywordUseMapGenerator, kNoArguments);
    FUN_1000d398("StringTableID", kKeywordStringTableID, kNoArguments);
    FUN_1000d398("ShallowsElevation", kKeywordShallowsElevation, kIntegers);
    FUN_1000d398("ShallowsWidth", kKeywordShallowsWidth, kIntegers);
    FUN_1000d398("MaxShallowConnectionsPerPlayer", kKeywordMaxShallowConnectionsPerPlayer, kIntegers);
    FUN_1000d398("GenerateShallows", kKeywordGenerateShallows, kIntegers);
    FUN_1000d398("AvailableAnimals", kKeywordAvailableAnimals, kIntegers);
    FUN_1000d398("OuterPushFromMapCenter", kKeywordOuterPushFromMapCenter, kIntegers);
    FUN_1000d398("InnerPushFromMapCenter", kKeywordInnerPushFromMapCenter, kIntegers);
    FUN_1000d398("MinimumStartPositionToMapEdge", kKeywordMinimumStartPositionToMapEdge, kIntegers);
    FUN_1000d398("MapCharacteristics", kKeywordMapCharacteristics, kIntegers);
#ifdef PORT
    FUN_1000d398("IsSpaceMap", kKeywordIsSpaceMap, kIntegers);
    FUN_1000d398("NumMoons", kKeywordNumMoons, kIntegers);
    FUN_1000d398("MoonSize", kKeywordMoonSize, kIntegers);
    FUN_1000d398("MoonResources", kKeywordMoonResources, kIntegers);
    FUN_1000d398("NumPlanets", kKeywordNumPlanets, kIntegers);
#endif
}

void FUN_1000d398(const UString &name, S32 id, S32 arguments)
{
    std::pair<UString, RandomMapKeyword> entry;
    RandomMapKeyword keyword;

    keyword.id = id;
    keyword.arguments = arguments;
    entry.first = name;
    entry.second = keyword;
    gKeywords.insert(entry);
}

void FUN_1000d40c(RandomMap &map)
{
    UString number;
    U32 i;

    gMacros.clear();
    FUN_1000dbb8("IslandMap", "1");
    FUN_1000dbb8("WaterlessMap", "2");
#ifdef PORT
    FUN_1000dbb8("PlanetsMap", "4");
    FUN_1000dbb8("EarthMap", "8");
    FUN_1000dbb8("MarsMap", "16");
#endif
    FUN_1000dbb8("true", "1");
    FUN_1000dbb8("false", "0");
#ifdef PORT
    if (IsFixed(kFixMapScriptsAreRead))
        FUN_1000dbb8("Infinity", "-1");     // the same in 32 bits; "%d" takes the original's for 0
    else
#endif
    FUN_1000dbb8("Infinity", "0xFFFFFFFF");
    sprintf(number, "%d", map.startEpoch);
    FUN_1000dbb8("$StartEpoch", number);
    sprintf(number, "%d", map.playerCount);
    FUN_1000dbb8("$PlayerCount", number);
    sprintf(number, "%d", map.mapSize);
    FUN_1000dbb8("$MapSize", number);
    sprintf(number, "%d", 0);
    FUN_1000dbb8("TinyMap", number);
    sprintf(number, "%d", 1);
    FUN_1000dbb8("SmallMap", number);
    sprintf(number, "%d", 2);
    FUN_1000dbb8("MediumMap", number);
    sprintf(number, "%d", 3);
    FUN_1000dbb8("LargeMap", number);
    sprintf(number, "%d", 4);
    FUN_1000dbb8("HugeMap", number);
    sprintf(number, "%d", 5);
    FUN_1000dbb8("GiganticMap", number);
    sprintf(number, "%d", kResourceStone);
    FUN_1000dbb8("Stone", number);
    sprintf(number, "%d", kResourceGold);
    FUN_1000dbb8("Gold", number);
    sprintf(number, "%d", kResourceTree);
    FUN_1000dbb8("Tree", number);
    sprintf(number, "%d", kResourceBerry);
    FUN_1000dbb8("Berry", number);
    sprintf(number, "%d", kResourceAnimal);
    FUN_1000dbb8("Animal", number);
    sprintf(number, "%d", kResourceFish);
    FUN_1000dbb8("Fish", number);
    sprintf(number, "%d", kResourceSteel);
    FUN_1000dbb8("Steel", number);
    FUN_1000dbb8("Iron", number);
    FUN_1000dbb8("PaleoEpoch", "0");
    FUN_1000dbb8("StoneEpoch", "1");
    FUN_1000dbb8("CopperEpoch", "2");
    FUN_1000dbb8("BronzeEpoch", "3");
    FUN_1000dbb8("DarkEpoch", "4");
    FUN_1000dbb8("MiddleEpoch", "5");
    FUN_1000dbb8("RenaissanceEpoch", "6");
    FUN_1000dbb8("ImperialEpoch", "7");
    FUN_1000dbb8("IndustrialEpoch", "8");
    FUN_1000dbb8("WW1Epoch", "9");
    FUN_1000dbb8("WW2Epoch", "10");
    FUN_1000dbb8("ModernEpoch", "11");
    FUN_1000dbb8("InformationEpoch", "12");
    FUN_1000dbb8("NanoEpoch", "13");
    for (i = 0; i < map.units.size(); i++) {
        sprintf(number, "%d", i);
        FUN_1000dbb8(map.units[i].name, number);
    }
    for (i = 0; i < map.textureNames.size(); i++) {
        sprintf(number, "%d", map.textureNames[i].id);
        FUN_1000dbb8(map.textureNames[i].name, number);
    }
    for (i = 0; i < map.terrainNames.size(); i++) {
        sprintf(number, "%d", map.terrainNames[i].id);
        FUN_1000dbb8(map.terrainNames[i].name, number);
    }
}

void FUN_1000dbb8(const UString &name, const UString &value)
{
    std::pair<UString, UString> entry;

    entry.first = name;
    entry.second = value;
    gMacros.insert(entry);
}

void FUN_1000dc2c()
{
    gFunctions.clear();
    FUN_1000de19("Between", kFunctionBetween);
    FUN_1000de19("OneOf", kFunctionOneOf);
    FUN_1000de19("AND", kFunctionAnd);
    FUN_1000de19("OR", kFunctionOr);
    FUN_1000de19("XOR", kFunctionXor);
    FUN_1000de19("NOT", kFunctionNot);
    FUN_1000de19("EQ", kFunctionEqual);
    FUN_1000de19("NEQ", kFunctionNotEqual);
    FUN_1000de19("LT", kFunctionLess);
    FUN_1000de19("LTEQ", kFunctionLessEqual);
    FUN_1000de19("GT", kFunctionGreater);
    FUN_1000de19("GTEQ", kFunctionGreaterEqual);
    FUN_1000de19("PERCENT", kFunctionPercent);
    FUN_1000de19("DEFINED", kFunctionDefined);
    FUN_1000de19("NOTDEFINED", kFunctionNotDefined);
}

void FUN_1000de19(const UString &name, S32 id)
{
    std::pair<UString, S32> entry;

    entry.first = name;
    entry.second = id;
    gFunctions.insert(entry);
}

void FUN_1000de77(RandomMap &map, const UString &name)
{
    FSFileSpec file(map.scripts);
    UString line((U32)512);
    char buffer[512];

    file.SetFile(name + ".rmv");
    file.GetVolume() + file.GetDirectory() + file.GetFile();    // left over, for nothing
    FILE *stream = fopen(file.GetVolume() + file.GetDirectory() + file.GetFile(), "r");
    if (stream != 0) {
        bool isAtEnd;
        do {
            isAtEnd = fgets(buffer, sizeof buffer, stream) == 0;
            if (!isAtEnd) {
                line = buffer;
                FUN_1000dfb6(map, line);
            }
        } while (!isAtEnd);
        fclose(stream);
    }
#ifdef PORT
    else if (const char *text = PlanetsFindScript(name)) {
        while (*text != 0) {
            const char *end = strchr(text, '\n') + 1;
            line = std::string(text, end).c_str();
            FUN_1000dfb6(map, line);
            text = end;
        }
    }
#endif
}

static void PlaceUnit(RandomMap &map, const std::vector<float> &floats, bool isWorlds, bool isInRing)
{
    if (floats.size() <= 2)
        return;
    RandomMapUnit unit;
    unit.unit = (S32)floats[0];
    unit.x = floats[1];
    unit.y = floats[2];
#ifdef PORT
    unit.field_10 = 0;
#endif
    unit.isWorlds = isWorlds;
    unit.isInRing = isInRing;
    unit.isAbsolute = false;
    if (floats.size() == 4)
        unit.angle = floats[3] * kDegree;
    else
        unit.angle = 3.1415927f;
    map.startUnits.push_back(unit);
}

void FUN_1000dfb6(RandomMap &map, const UString &line)
{
    std::vector<float> floats;
    std::vector<U32> integers;
    Words tokens;
    Words words;
    UString separators(" \t\n,");
    UString quotes("\"");
    UString brackets("()");
    float number = 0.0f;
    S32 first = 0;
    S32 second = 0;
    U32 i;

    line.NestedTokenize(separators, brackets, tokens);
    if (tokens.empty() || tokens[0].Find("//") != tokens[0].GetLength())
        return;
    FUN_1000ba58(tokens, words);
    U32 keyword = FUN_1000fece(words[0]);
    U32 arguments = FUN_1000ff26(words[0]);

    if (keyword < 100 || keyword == kKeywordUseMapGenerator || keyword == kKeywordStringTableID
        || (!gConditions.empty() && gConditions.back() != kConditionActive)) {
        switch (keyword) {
        case kKeywordDefine:
            if (gConditions.empty() || gConditions.back() == kConditionActive) {
                words[1].NestedTokenize(separators, brackets, tokens);
                FUN_1000ba58(tokens, words);
                FUN_1000dbb8(tokens[0], words[1]);
            }
            break;
        case kKeywordIf:
            if (!gConditions.empty() && gConditions.back() == kConditionDone)
                gConditions.push_back(kConditionDone);
            else if (!gConditions.empty() && gConditions.back() == kConditionWaiting)
                gConditions.push_back(kConditionDone);
            else if (FUN_1000fb67(map, words[1]) != 0)
                gConditions.push_back(kConditionActive);
            else
                gConditions.push_back(kConditionWaiting);
            break;
        case kKeywordElif:
            if (gConditions.back() == kConditionDone)
                break;
            if (gConditions.back() == kConditionWaiting) {
                if (FUN_1000fb67(map, words[1]) != 0)
                    gConditions.back() = kConditionActive;
            } else {
                gConditions.back() = kConditionDone;
            }
            break;
        case kKeywordElse:
            if (gConditions.back() == kConditionDone)
                break;
            if (gConditions.back() == kConditionWaiting)
                gConditions.back() = kConditionActive;
            else
                gConditions.back() = kConditionDone;
            break;
        case kKeywordEndif:
            gConditions.pop_back();
            break;
        case kKeywordInclude:
            if (gConditions.empty() || gConditions.back() == kConditionActive) {
                line.Tokenize(quotes, tokens);
                FUN_1000de77(map, tokens[1]);
            }
            break;
        }
        return;
    }

    if (arguments == kIntegers) {
        FUN_1000b94e(map, words[1], integers);
        if (integers.size() != 0)
            first = integers[0];
        if (integers.size() > 1)
            second = integers[1];
    } else {
        FUN_1000c15f(map, words[1], floats);
        if (floats.size() != 0)
            number = floats[0];
    }
    if (keyword >= kFirstUserKeyword && gUserKeyword != 0) {
        gUserKeyword(map, keyword, arguments, integers, floats);
        return;
    }
    switch (keyword) {
    case kKeywordMaxIntElevation:
        map.maxIntElevation = first;
        break;
    case kKeywordMinIntElevation:
        map.minIntElevation = first;
        break;
    case kKeywordWaterBorder:
        map.waterBorder = first;
        break;
    case kKeywordRiverWidth:
        map.riverWidth = first;
        break;
    case kKeywordShallowsWidth:
        map.shallowsWidth = first;
        break;
    case kKeywordMaxShallowConnectionsPerPlayer:
        map.maxShallowConnectionsPerPlayer = first;
        break;
    case kKeywordPlayerFlatClumps:
        map.playerFlatClumps = first;
        break;
    case kKeywordPlayerLandClumps:
        map.playerLandClumps = first;
        break;
    case kKeywordOuterPushFromMapCenter:
        map.outerPushFromMapCenter = first;
        break;
    case kKeywordInnerPushFromMapCenter:
        map.innerPushFromMapCenter = first;
        break;
    case kKeywordMinimumStartPositionToMapEdge:
        map.minimumStartPositionToMapEdge = first;
        break;
    case kKeywordNumOuterNeutrals:
        map.numOuterNeutrals = first;
        break;
    case kKeywordOuterNeutralLandClumps:
        map.outerNeutralLandClumps = first;
        break;
    case kKeywordOuterNeutralFlatClumps:
        map.outerNeutralFlatClumps = first;
        break;
    case kKeywordNumInnerNeutrals:
        map.numInnerNeutrals = first;
        break;
    case kKeywordInnerNeutralLandClumps:
        map.innerNeutralLandClumps = first;
        break;
    case kKeywordInnerNeutralFlatClumps:
        map.innerNeutralFlatClumps = first;
        break;
    case kKeywordForestsPerPlayer:
        map.forestsPerPlayer = first;
        break;
    case kKeywordMaxClumpsPerForest:
        map.maxClumpsPerForest = first;
        break;
    case kKeywordMaxTreeLoopCount:
        map.maxTreeLoopCount = first;
        break;
    case kKeywordMaximumTreesPerClump:
        map.maximumTreesPerClump = first;
        break;
    case kKeywordResourceToEdgeDistance:
        map.resourceToEdgeDistance = first;
        break;
    case kKeywordResourceToWaterDistance:
        map.resourceToWaterDistance = first;
        break;
    case kKeywordCliffTexture:
        map.cliffTexture = first;
        break;
    case kKeywordMaxLoopCount:
        map.maxLoopCount = first;
        break;
    case kKeywordMaxIterationsClumpGrowth:
        map.maxIterationsClumpGrowth = first;
        break;
    case kKeywordInitialElevation:
        map.initialElevation = (KEPT)first;
        break;
    case kKeywordFlatElevation:
        map.flatElevation = (KEPT)first;
        break;
    case kKeywordLandElevationThreshold:
        map.landElevationThreshold = (KEPT)first;
        break;
    case kKeywordPlaceWorldUnitInRing:
        PlaceUnit(map, floats, true, true);
#ifdef PORT
        if (IsFixed(kFixMapScriptsAreRead))
            break;
#endif
        // the original's mistake: goes on, and first is 0
    case kKeywordShallowsElevation:
        map.shallowsElevation = (KEPT)first;
        break;
    case kKeywordMaxResourceElevation:
        map.maxResourceElevation = (KEPT)first;
        break;
    case kKeywordMaxTreeElevation:
        map.maxTreeElevation = (KEPT)first;
        break;
    case kKeywordElevationScale:
        map.elevationScale = number;
        break;
    case kKeywordHeightMapChaos:
        map.heightMapChaos = number;
        break;
    case kKeywordHeightMapSmoothness:
        map.heightMapSmoothness = number;
        break;
    case kKeywordPercentLand:
        map.percentLand = number;
        break;
    case kKeywordCoastalToDeeperWaterPercentage:
        map.coastalToDeeperWaterPercentage = number;
        break;
    case kKeywordLandfillPercentage:
        map.landfillPercentage = number;
        break;
    case kKeywordPlayerInnerRadius:
        map.playerInnerRadius = number;
        break;
    case kKeywordPlayerOuterRadius:
        map.playerOuterRadius = number;
        break;
    case kKeywordPlayerPercentFlat:
        map.playerPercentFlat = number;
        break;
    case kKeywordPlayerTreePercentage:
        map.playerTreePercentage = number;
        break;
    case kKeywordPlayerFlatChaos:
        map.playerFlatChaos = number;
        break;
    case kKeywordPlayerLandChaos:
        map.playerLandChaos = number;
        break;
    case kKeywordNeutralInnerRadius:
        map.neutralInnerRadius = number;
        break;
    case kKeywordNeutralOuterRadius:
        map.neutralOuterRadius = number;
        break;
    case kKeywordOuterNeutralPercentLand:
        map.outerNeutralPercentLand = number;
        break;
    case kKeywordOuterNeutralPercentFlat:
        map.outerNeutralPercentFlat = number;
        break;
    case kKeywordOuterNeutralTreePercentage:
        map.outerNeutralTreePercentage = number;
        break;
    case kKeywordOuterNeutralLandChaos:
        map.outerNeutralLandChaos = number;
        break;
    case kKeywordOuterNeutralFlatChaos:
        map.outerNeutralFlatChaos = number;
        break;
    case kKeywordInnerNeutralPercentLand:
        map.innerNeutralPercentLand = number;
        break;
    case kKeywordInnerNeutralPercentFlat:
        map.innerNeutralPercentFlat = number;
        break;
    case kKeywordInnerNeutralTreePercentage:
        map.innerNeutralTreePercentage = number;
        break;
    case kKeywordInnerNeutralLandChaos:
        map.innerNeutralLandChaos = number;
        break;
    case kKeywordInnerNeutralFlatChaos:
        map.innerNeutralFlatChaos = number;
        break;
    case kKeywordForestFreeRadius:
        map.forestFreeRadius = number;
        break;
    case kKeywordForestChaosLevel:
        map.forestChaosLevel = number;
        break;
    case kKeywordResourceSeperation:
        map.resourceSeperation = number;
        break;
    case kKeywordTerrainChaos:
        map.terrainChaos = number;
        break;
    case kKeywordConvergentSampleSize:
        map.convergentSampleSize = number;
        break;
    case kKeywordConvergentThreshold:
        map.convergentThreshold = number;
        break;
    case kKeywordMaxAngleBetweenTeamMembers:
        map.maxAngleBetweenTeamMembers = number * kDegree;
        break;
    case kKeywordTeamGrowth:
        map.teamGrowth = first > 0;
        break;
    case kKeywordFilterHeightMap:
        map.filterHeightMap = first > 0;
        break;
    case kKeywordTestingLandDistribution:
        map.testingLandDistribution = first > 0;
        break;
    case kKeywordGenerateShallows:
        map.generateShallows = first == 1;
        break;
#ifdef PORT
    case kKeywordIsSpaceMap:
        map.isSpaceMap = first == 1;
        break;
    case kKeywordNumMoons:
        map.numMoons = first > 0 ? first : 0;
        break;
    case kKeywordMoonSize:
        map.moonSize = first > 0 ? first : 1;
        break;
    case kKeywordMoonResources:
        map.moonResources = first > 0 ? first : 0;
        break;
    case kKeywordNumPlanets:
        map.numPlanets = first > 0 ? first : 0;
        break;
#endif
    case kKeywordAvailableForests:
        map.availableForests.clear();
        for (i = 0; i < integers.size(); i++)
            map.availableForests.push_back(integers[i]);
        break;
    case kKeywordAvailableAnimals:
        map.availableAnimals.clear();
        for (i = 0; i < integers.size(); i++)
            map.availableAnimals.push_back(integers[i]);
        break;
    case kKeywordDefineRandomHerdSet:
        map.randomHerdSet.clear();
        for (i = 0; i < integers.size(); i++)
            map.randomHerdSet.push_back(integers[i]);
        break;
    case kKeywordResourcePerPlayer:
        if (first < kResourceTypes && second >= 0)
            map.resourcePerPlayer[first] = second;
        break;
    case kKeywordResourcePerNeutralLand:
        if (first < kResourceTypes && second >= 0)
            map.resourcePerNeutralLand[first] = second;
        break;
    case kKeywordResourceTerrainTexture:
        if (integers.size() == 2 && integers[0] < kResourceTypes)
            map.resourceTerrainTexture[integers[0]] = integers[1];
        break;
    case kKeywordResourcePlacementLimit:
        if (integers.size() == 3) {
            map.resourcePlacementLimit[integers[0]].minimum = integers[1] * integers[1];
            map.resourcePlacementLimit[integers[0]].maximum = integers[2] * integers[2];
        }
        break;
    case kKeywordPlaceResourceInRing:
        if (integers.size() == 3) {
            RandomMapRingResource resource;
            resource.type = integers[0];
            if ((U32)resource.type < kResourceTypes) {
                resource.minimum = integers[1];
                resource.maximum = integers[2];
                map.ringResources.push_back(resource);
            }
        }
        break;
    case kKeywordDefineForest:
        if (integers.size() > 2) {
            map.forests.push_back(RandomMapForest());
            map.forests.back().id = integers[0];
            map.forests.back().texture = integers[1];
            for (i = 2; i < integers.size(); i++)
                map.forests.back().trees.push_back(integers[i]);
        }
        break;
    case kKeywordDefineHerd:
        if (integers.size() == 5) {
            RandomMapHerd herd;
            herd.id = integers[0];
            herd.animal = integers[1];
            herd.count = integers[2];
            herd.minimumDistance = integers[3];
            herd.maximumDistance = integers[4];
            map.herds.push_back(herd);
        }
        break;
    case kKeywordHerdPerPlayer:
        if (integers.size() == 2) {
            RandomMapHerdPlacement placement;
            placement.herd = integers[0];
            placement.isPerPlayer = true;
            placement.isRandom = false;
            for (i = 0; i < (U32)integers[1] && integers[1] > 0; i++)
                map.herdPlacements.push_back(placement);
        }
        break;
    case kKeywordHerdPerNeutral:
        if (integers.size() == 2) {
            RandomMapHerdPlacement placement;
            placement.herd = integers[0];
            placement.isPerPlayer = false;
            placement.isRandom = false;
            for (i = 0; i < (U32)integers[1] && integers[1] > 0; i++)
                map.herdPlacements.push_back(placement);
        }
        break;
    case kKeywordRandomHerdPerPlayer:
        if (integers.size() == 1) {
            RandomMapHerdPlacement placement;
            placement.herd = 0;
            placement.isPerPlayer = true;
            placement.isRandom = true;
            for (i = 0; i < (U32)integers[0] && integers[0] > 0; i++)
                map.herdPlacements.push_back(placement);
        }
        break;
    case kKeywordRandomHerdPerNeutral:
        if (integers.size() == 1) {
            RandomMapHerdPlacement placement;
            placement.herd = 0;
            placement.isPerPlayer = false;
            placement.isRandom = true;
            for (i = 0; i < (U32)integers[0] && integers[0] > 0; i++)
                map.herdPlacements.push_back(placement);
        }
        break;
    case kKeywordTerrainRegion: {
        RandomMapTerrainRegion region;
        if (integers.size() == 3) {
            region.low = integers[0] * 0.01f;
            region.high = integers[1] * 0.01f;
        }
        for (i = 0; i < map.terrains.size(); i++)
            if (map.terrains[i].id == integers[2]) {
                region.terrain = i;
                map.terrainRegions.push_back(region);
                break;
            }
        break;
    }
    case kKeywordDeclareRandomMapTerrain:
        if (integers.size() == 2) {
            for (i = 0; i < map.terrains.size(); i++)
                if (map.terrains[i].id == first)
                    break;
            if (i == map.terrains.size()) {
                RandomMapTerrain terrain;
                terrain.id = first;
                for (U32 j = 0; j < sizeof terrain.textures / sizeof terrain.textures[0]; j++)
                    terrain.textures[j] = second;
                map.terrains.push_back(terrain);
            }
        }
        break;
    case kKeywordRandomMapTerrainRange:
        if (integers.size() == 4)
            for (i = 0; i < map.terrains.size(); i++)
                if (map.terrains[i].id == integers[0]) {
                    U32 from = integers[1] + 10;
                    U32 to = integers[2] + 10;
                    if (from < 31 && to < 31)
                        for (U32 j = from; j <= to; j++)
                            map.terrains[i].textures[j] = integers[3];
                    break;
                }
        break;
    case kKeywordPlaceUnit:
        PlaceUnit(map, floats, false, false);
        break;
    case kKeywordPlaceWorldUnit:
        PlaceUnit(map, floats, true, false);
        break;
    case kKeywordPlaceUnitInRing:
        PlaceUnit(map, floats, false, true);
        break;
    case kKeywordPlaceWall:
        if (integers.size() == 5) {
            RandomMapWall wall;
            wall.unit = integers[0];
            wall.fromX = integers[1];
            wall.fromY = integers[2];
            wall.toX = integers[3];
            wall.toY = integers[4];
            map.walls.push_back(wall);
        }
        break;
    case kKeywordMapCharacteristics:
        map.mapCharacteristics = 0;
        for (i = 0; i < integers.size(); i++)
            map.mapCharacteristics |= integers[i];
        break;
    }
}

// A number, or a function of up to two of them. What's in parentheses within
// the arguments isn't kept together, so functions can't be nested.
S32 FUN_1000fb67(RandomMap &map, const UString &text)
{
    Words tokens;
    Words words;
    UString separators(" \t(),");
    S32 result = 0;

    text.Tokenize(separators, tokens);
    FUN_1000ba58(tokens, words);
    U32 function = FUN_1000c138(words[0]);
    if (words.size() == 1) {
        if (sscanf(words[0], "%d", &result) != 1) {
            PrintError("an unknown word", words[0]);
        }
    } else if (function >= kFunctionAnd && function <= kFunctionPercent) {
        if (words.size() < 2 || words.size() > 3) {
            PrintError("too many arguments", words[0]);
        }
        S32 left = FUN_1000fb67(map, words[1]);
        S32 right = 0;
        if (words.size() == 3)
            right = FUN_1000fb67(map, words[2]);
        switch (function) {
        case kFunctionAnd:
            result = left != 0 && right != 0;
            break;
        case kFunctionOr:
            result = left != 0 || right != 0;
            break;
        case kFunctionXor:
            result = (left != 0 || right != 0) && left != right;
            break;
        case kFunctionNot:
            result = left == 0;
            break;
        case kFunctionEqual:
            result = left == right;
            break;
        case kFunctionNotEqual:
            result = left != right;
            break;
        case kFunctionLess:
            result = left < right;
            break;
        case kFunctionLessEqual:
            result = left <= right;
            break;
        case kFunctionGreater:
            result = left > right;
            break;
        case kFunctionGreaterEqual:
            result = left >= right;
            break;
        case kFunctionPercent:
            if (left == 0)
                result = 0;
            else if (left == 100)
                result = 1;
            else
                result = map.randomIntegers.Generate(0, 99) <= left - 1;
            if (left < 0 || left > 100) {
                PrintError("not a percentage", words[0]);
            }
            break;
        }
#ifdef PORT
    } else if (IsFixed(kFixMapScriptsAreRead) ? function != kFunctionDefined && function != kFunctionNotDefined
                                              : function < kFunctionDefined && function > kFunctionNotDefined) {
#else
    } else if (function < kFunctionDefined && function > kFunctionNotDefined) {
#endif
        // the original's mistake: never true
        result = 0;
        PrintError("an unknown function", words[0]);
    } else {
        if (words.size() != 2) {
            PrintError("too many arguments", words[0]);
        }
        bool isDefined = gMacros.find(tokens[1]) != gMacros.end();
        if (function == kFunctionDefined)
            result = isDefined;
        else if (function == kFunctionNotDefined)
            result = !isDefined;
    }
    return result;
}

U32 FUN_1000fece(const UString &name)
{
    KeywordTable::iterator found = gKeywords.find(name);

    U32 id;
    if (found != gKeywords.end()) {
        id = found->second.id;
    } else {
        id = 0;
        PrintError("an unknown keyword", name);
    }
    return id;
}

U32 FUN_1000ff26(const UString &name)
{
    KeywordTable::iterator found = gKeywords.find(name);

    if (found != gKeywords.end())
        return found->second.arguments;
    return 0;
}

// The defaults that aren't whole numbers.
static const struct {
    float coastalToDeeperWaterPercentage;
    float convergentSampleSize;
    float convergentThreshold;
    float forestChaosLevel;
    float forestFreeRadius;
    float innerNeutralFlatChaos;
    float innerNeutralLandChaos;
    float innerNeutralPercentFlat;
    float innerNeutralPercentLand;
    float innerNeutralTreePercentage;
    float maxAngleBetweenTeamMembers;
    float neutralInnerRadius;
    float neutralOuterRadius;
    float outerNeutralFlatChaos;
    float outerNeutralLandChaos;
    float outerNeutralPercentFlat;
    float outerNeutralPercentLand;
    float outerNeutralTreePercentage;
    float percentLand;
    float playerFlatChaos;
    float playerInnerRadius;
    float playerLandChaos;
    float playerOuterRadius;
    float playerPercentFlat;
    float playerTreePercentage;
    float terrainChaos;
    float heightMapChaos;
    float heightMapSmoothness;
    float landfillPercentage;
    float resourceSeperation;
} kDefaults = {
    0.0f,
    32.0f,
    0.1f,
    0.1f,
    10.0f,
    0.7f,
    0.7f,
    0.9f,
    0.25f,
    0.0f,
    360.0f, // radians, though a script has degrees
    0.1f,
    0.4f,
    0.7f,
    0.7f,
    0.9f,
    0.25f,
    0.7f,
    0.6f,
    0.7f,
    0.5f,
    0.7f,
    0.8f,
    0.75f,
    0.4f,
    10.0f,
    1.0f,
    0.2f,
    0.0f,
    3.0f,
};

void FUN_1000ff4d(RandomMap &map)
{
    map.ringResources.clear();
    map.terrains.clear();
    map.terrainRegions.clear();
    for (U32 i = 0; i < kResourceTypes; i++) {
        map.resourcePlacementLimit[i].minimum = 0;
        map.resourcePlacementLimit[i].maximum = 0xffffffff;
        map.resourcePerPlayer[i] = 0;
        map.resourcePerNeutralLand[i] = 0;
        map.resourceTerrainTexture[i] = -1;
    }
    map.cliffTexture = -1;
    map.resourceSeperation = kDefaults.resourceSeperation;
    map.mapCharacteristics = 0;
    map.landElevationThreshold = 0.0f;
    map.initialElevation = 0.0f;
    map.heightMapChaos = kDefaults.heightMapChaos;
    map.heightMapSmoothness = kDefaults.heightMapSmoothness;
    map.convergentSampleSize = kDefaults.convergentSampleSize;
    map.convergentThreshold = kDefaults.convergentThreshold;
    map.percentLand = kDefaults.percentLand;
    map.playerPercentFlat = kDefaults.playerPercentFlat;
    map.playerInnerRadius = kDefaults.playerInnerRadius;
    map.playerOuterRadius = kDefaults.playerOuterRadius;
    map.landfillPercentage = kDefaults.landfillPercentage;
    map.neutralInnerRadius = kDefaults.neutralInnerRadius;
    map.neutralOuterRadius = kDefaults.neutralOuterRadius;
    map.maxAngleBetweenTeamMembers = kDefaults.maxAngleBetweenTeamMembers;
    map.maxLoopCount = 2000;
    map.maxIntElevation = 20;
    map.minIntElevation = -10;
    map.flatElevation = 0.0f;
    map.maxResourceElevation = 20.0f;
    map.maxTreeElevation = 20.0f;
    map.maxIterationsClumpGrowth = 1000;
    map.forestChaosLevel = kDefaults.forestChaosLevel;
    map.maxClumpsPerForest = 4;
    map.forestsPerPlayer = 3;
    map.maxTreeLoopCount = 1000;
    map.filterHeightMap = true;
    map.testingLandDistribution = false;
    map.resourceToWaterDistance = 3;
    map.resourceToEdgeDistance = 3;
    map.waterBorder = 7;
    map.forestFreeRadius = kDefaults.forestFreeRadius;
    map.maximumTreesPerClump = 10000;
    map.innerNeutralFlatChaos = kDefaults.innerNeutralFlatChaos;
    map.innerNeutralLandChaos = kDefaults.innerNeutralLandChaos;
    map.innerNeutralTreePercentage = kDefaults.innerNeutralTreePercentage;
    map.innerNeutralPercentFlat = kDefaults.innerNeutralPercentFlat;
    map.innerNeutralPercentLand = kDefaults.innerNeutralPercentLand;
    map.outerNeutralFlatChaos = kDefaults.outerNeutralFlatChaos;
    map.outerNeutralLandChaos = kDefaults.outerNeutralLandChaos;
    map.outerNeutralTreePercentage = kDefaults.outerNeutralTreePercentage;
    map.outerNeutralPercentFlat = kDefaults.outerNeutralPercentFlat;
    map.outerNeutralPercentLand = kDefaults.outerNeutralPercentLand;
    map.playerFlatChaos = kDefaults.playerFlatChaos;
    map.playerLandChaos = kDefaults.playerLandChaos;
    map.playerTreePercentage = kDefaults.playerTreePercentage;
    map.numInnerNeutrals = 1;
    map.numOuterNeutrals = 1;
    map.innerNeutralFlatClumps = 3;
    map.innerNeutralLandClumps = 3;
    map.outerNeutralFlatClumps = 3;
    map.outerNeutralLandClumps = 3;
    map.playerFlatClumps = 3;
    map.playerLandClumps = 3;
    map.coastalToDeeperWaterPercentage = kDefaults.coastalToDeeperWaterPercentage;
    map.riverWidth = 0;
    map.teamGrowth = false;
    map.terrainChaos = kDefaults.terrainChaos;
    map.shallowsElevation = -1.0f;
    map.shallowsWidth = 0;
    map.maxShallowConnectionsPerPlayer = 0;
    map.generateShallows = false;
    map.availableAnimals.clear();
    map.outerPushFromMapCenter = 0;
    map.innerPushFromMapCenter = 0;
    map.minimumStartPositionToMapEdge = 0;
#ifdef PORT
    map.isSpaceMap = false;
    map.numMoons = 0;
    map.moonSize = 5;
    map.moonResources = 5;
    map.numPlanets = 0;
    map.planets.clear();
#endif
}
